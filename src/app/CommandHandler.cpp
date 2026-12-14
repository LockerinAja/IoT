#include "CommandHandler.h"

#include <Arduino.h>
#include <string.h>

#include "config/Secrets.h"
#include "net/MqttLink.h"
#include "net/TimeSync.h"
#include "protocol/Messages.h"

bool CommandHandler::enqueue(const CommandMessage& command) {
  if (inboxCount_ == AppConfig::COMMAND_INBOX_SIZE) {
    Serial.println(F("[CMD] antrean penuh, command dibuang (backend akan timeout)"));
    return false;
  }
  inbox_[(inboxHead_ + inboxCount_) % AppConfig::COMMAND_INBOX_SIZE] = command;
  ++inboxCount_;
  return true;
}

void CommandHandler::processNext() {
  if (inboxCount_ == 0) return;
  const CommandMessage command = inbox_[inboxHead_];
  inboxHead_ = (inboxHead_ + 1) % AppConfig::COMMAND_INBOX_SIZE;
  --inboxCount_;

  // Command ganda: kirim hasil tersimpan, jangan jalankan lagi.
  CommandResult result;
  if (cache_.find(command.commandId, result)) {
    publish(result);
    return;
  }

  const int64_t now = TimeSync::now();
  memcpy(result.commandId, command.commandId, sizeof(result.commandId));
  memcpy(result.boxId, command.boxId, sizeof(result.boxId));
  result.error = validate(command, now);
  result.ok = result.error == CommandError::None;
  result.timestamp = now;
  if (result.ok) execute(command);

  Serial.printf_P(PSTR("[CMD] type=%u ok=%d error=%u\n"), static_cast<unsigned>(command.type), result.ok,
                  static_cast<unsigned>(result.error));
  if (!cache_.remember(result)) Serial.println(F("[CMD] gagal menyimpan cache command"));
  publish(result);
}

void CommandHandler::flushPending() {
  CommandResult result;
  if (MqttLink::connected() && cache_.nextUndelivered(result)) publish(result);
}

CommandError CommandHandler::validate(const CommandMessage& command, int64_t now) const {
  if (now == 0 || now >= command.expiresAt) return CommandError::Expired;
  if (strcmp(command.boxId, BOX_ID) != 0) return CommandError::UnknownBox;
  if (command.type == CommandType::Unknown) return CommandError::Unsupported;
  return CommandError::None;
}

void CommandHandler::execute(const CommandMessage& command) {
  switch (command.type) {
    case CommandType::Unlock:
      box_.unlock();  // tetap bekerja walau box di-deactivate
      break;
    case CommandType::Deactivate:
    case CommandType::Activate:
      // Flag config dan command: yang lebih baru (issuedAt vs generatedAt) yang menang.
      if (state_.applyEnabled(command.type == CommandType::Activate, command.issuedAt)) state_.save();
      break;
    case CommandType::MaintenanceOn:
    case CommandType::MaintenanceOff:
      box_.setMaintenance(command.type == CommandType::MaintenanceOn);
      break;
    case CommandType::Reset:
      box_.reset();
      break;
    case CommandType::Unknown:
      break;
  }
}

void CommandHandler::publish(const CommandResult& result) {
  char payload[256];
  const size_t length = Messages::writeCommandResult(payload, sizeof(payload), result);
  if (length && MqttLink::publish("command-result", payload, length, false, 1)) cache_.markDelivered(result.commandId);
}
