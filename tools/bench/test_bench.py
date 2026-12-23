import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch
import setup_desk as desk
from pair import challenge


class Bench(unittest.TestCase):
    def test_boards(self):
        for name in ['ESP32-D0WD-V3 (revision v3.0)', 'ESP32-PICO-D4','ESP32 (revision 1)']:
            self.assertEqual(desk.identify('Chip type: '+name),'Classic')
        self.assertEqual(desk.identify('Chip is ESP32-S3 (QFN56)'), 'S3')
        for chip in ['ESP32-S2', 'ESP32-C3', 'COM4','ESP32-C6']:
            self.assertIsNone(desk.identify(chip))

    def test_separation(self):
        with TemporaryDirectory() as tmp:
            work=Path(tmp)
            s3=work/'DeskMonitor'
            peer=work/'DeskPeer'
            with patch.multiple(desk,WORK=work,S3=s3,PEER=peer), \
                    patch('builtins.input',side_effect=['home','','','']), \
                    patch('getpass.getpass',return_value='abc"123'):
                self.assertEqual(desk.configure(),desk.configure())
            self.assertEqual((s3/'bench_private.h').read_bytes(), (peer/'bench_private.h').read_bytes())
            self.assertFalse((peer/'secrets.h').exists())
            self.assertFalse((peer/'spotify_private.h').exists())
            self.assertIn('abc\\"123',(s3/'secrets.h').read_text())

    def test_pkce(self):
        self.assertEqual(challenge('dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk'),
                         'E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM')


if __name__=='__main__':
    unittest.main()
