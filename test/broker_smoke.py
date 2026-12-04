"""Broker integration smoke test; use ONLY a dedicated test location/device.
Requires paho-mqtt. Credentials supplied via environment, never CLI arguments.
Does not run unless --run-simulation is explicitly supplied.
"""
import argparse
import json
import os
import queue
import ssl
import time
import uuid
from datetime import datetime, timezone, timedelta

def run():
    parser = argparse.ArgumentParser()
    parser.add_argument('--run-simulation', action='store_true')
    args = parser.parse_args()
    if not args.run_simulation:
        parser.error('Use --run-simulation with a dedicated simulated box; commands change state.')
    import paho.mqtt.client as mqtt
    required = ['MQTT_HOST', 'MQTT_USERNAME', 'MQTT_PASSWORD', 'LOCATION_ID', 'BOX_ID']
    settings = {k: os.environ[k] for k in required}
    root = 'locker/' + str(uuid.UUID(settings['LOCATION_ID'])) + '/'
    box = str(uuid.UUID(settings['BOX_ID']))
    messages = queue.Queue()
    ready = __import__('threading').Event()
    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id='iot-test-' + uuid.uuid4().hex)
    client.username_pw_set(settings['MQTT_USERNAME'], settings['MQTT_PASSWORD'])
    client.tls_set(ca_certs=os.environ.get('MQTT_CA_FILE'), cert_reqs=ssl.CERT_REQUIRED)
    def connected(c, userdata, flags, reason, properties):
        if reason.is_failure:
            return
        c.subscribe([(root+'pong', 1), (root+'command-result', 1), (root+'status', 1)])
    client.on_connect = connected
    client.on_subscribe = lambda *args: ready.set()
    def received(c, userdata, msg):
        try:
            messages.put((msg.topic, json.loads(msg.payload)))
        except (ValueError, UnicodeError):
            pass
    client.on_message = received
    def await_message(suffix, key, value, timeout=9):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            try:
                topic, payload = messages.get(timeout=max(.01, deadline-time.monotonic()))
            except queue.Empty:
                break
            if topic == root+suffix and payload.get(key) == value:
                assert payload.get('v') == 1, payload
                return payload
        raise AssertionError('No matching response: '+suffix)
    def send(suffix, payload):
        client.publish(root+suffix, json.dumps(payload), qos=1).wait_for_publish(timeout=5)
    def ts(dt):
        return dt.isoformat(timespec='seconds').replace('+00:00', 'Z')
    try:
        client.connect(settings['MQTT_HOST'], int(os.environ.get('MQTT_PORT', '8883')), 30)
        client.loop_start()
        assert ready.wait(10), 'Broker subscription not ready'
        status = await_message('status', 'state', 'online', 15)
        assert 'sim' in status.get('fw', ''), 'Device must advertise simulation firmware'
        ping = str(uuid.uuid4())
        send('ping', {'v': 1, 'pingId': ping, 'ts': ts(datetime.now(timezone.utc))})
        await_message('pong', 'pingId', ping)
        print('PASS ping/pong')
        # Maintenance acknowledgement exercises valid dispatch without unlocking.
        for kind in ('MAINTENANCE_ON', 'maintenance_on', 'MAINTENANCE_OFF', 'maintenance_off'):
            now = datetime.now(timezone.utc)
            command = {'v': 1, 'commandId': str(uuid.uuid4()), 'boxId': box, 'type': kind,
                       'issuedAt': ts(now), 'expiresAt': ts(now+timedelta(seconds=10))}
            send('command', command)
            result = await_message('command-result', 'commandId', command['commandId'])
            assert result['ok'] is True and result['error'] is None, result
            print('PASS command spelling', kind)
        for kind, error, expired in [('NOT_SUPPORTED', 'unsupported', False),
                                     ('UNLOCK', 'expired', True), ('unlock', 'expired', True)]:
            now = datetime.now(timezone.utc)
            command = {'v': 1, 'commandId': str(uuid.uuid4()), 'boxId': box, 'type': kind,
                       'issuedAt': ts(now-timedelta(seconds=30) if expired else now),
                       'expiresAt': ts(now-timedelta(seconds=20) if expired else now+timedelta(seconds=10))}
            send('command', command)
            result = await_message('command-result', 'commandId', command['commandId'])
            assert result['ok'] is False and result['error'] == error, result
            send('command', command)
            again = await_message('command-result', 'commandId', command['commandId'])
            assert again == result, (result, again)
            print('PASS', error, 'and duplicate result')
    finally:
        client.disconnect()
        client.loop_stop()

if __name__ == '__main__':
    run()
