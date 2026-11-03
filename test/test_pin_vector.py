"""Independent contract fixture check. Run: python test/test_pin_vector.py"""
import hashlib
import unittest

class PinContractTest(unittest.TestCase):
    def test_backend_vector(self):
        salt = bytes.fromhex('00112233445566778899aabbccddeeff')
        actual = hashlib.sha256(salt + b'01234567AB').hexdigest()
        self.assertEqual(actual, '2b3543da626c52601983489d382c0d4c2490312802a20101a2b01459d663732b')

if __name__ == '__main__':
    unittest.main()
