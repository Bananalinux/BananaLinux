#!/usr/bin/env python3
"""Host regression tests (no physical device needed); real evdev needs device QA."""
import contextlib
import importlib.machinery
import importlib.util
from io import StringIO
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

path = Path(__file__).resolve().parents[1] / 'rootfs/usr/libexec/banana/gamepad-calibration'
loader = importlib.machinery.SourceFileLoader('cal', str(path))
spec = importlib.util.spec_from_loader('cal', loader)
cal = importlib.util.module_from_spec(spec)
loader.exec_module(cal)
example = '3 4 7 -720 0 720 -740 10 760 -755 -12 745 -701 5 731'
example_v2 = '4' + example[1:] + ' 1800 2545 1800 1272 1800 1272 1800 2545' + ' 0' * 8


class Calibration(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)
        self.tmp = Path(self.directory.name)
        self.sysfs = self.tmp / 'sys/rocknix-singleadc-joypad'
        self.sysfs.mkdir(parents=True)
        self.driver = self.sysfs / 'joystick_profile'
        self.driver.write_text('0\n')
        self.profile = self.tmp / 'calibration.conf'
        self.capabilities = self.sysfs / 'joystick_profile_version'
        self.capabilities.write_text('4\n')
        self.sticks = self.sysfs / 'joystick_sticks'
        self.sticks.write_text('2\n')
        self.header = 'banana-physical 2\n'
        self.lock = self.tmp / 'lock'
        self.data_failed = self.tmp / 'data-failed'
        self.addCleanup(patch.stopall)
        patch.multiple(cal, SYSFS=self.sysfs.parent, PROFILE=self.profile, LOCK=self.lock,
                       DATA_FAILED=self.data_failed).start()

    def seed_profile(self, content):
        self.profile.write_text(self.header + content.rstrip('\n') + '\n')

    def get_persisted(self):
        doc = self.profile.read_text()
        self.assertTrue(doc.startswith(self.header))
        return doc[len(self.header):]

    def test_save_restore_reset(self):
        self.assertEqual(cal.main(['save', example]), 0)
        self.assertEqual(self.driver.read_text(), example + '\n')
        self.assertEqual(self.get_persisted(), example + '\n')
        self.assertEqual(cal.main(['save', '0']), 0)
        self.assertEqual(self.driver.read_text(), '0\n')
        self.assertEqual(self.get_persisted(), '0\n')
        self.seed_profile(example + '\n')
        self.assertEqual(cal.main(['load']), 0)
        self.assertEqual(self.driver.read_text(), example + '\n')

    def test_directional_save_restore_and_reset(self):
        self.assertEqual(cal.main(['save', example_v2]), 0)
        self.assertEqual(self.driver.read_text(), example_v2 + '\n')
        self.assertEqual(self.get_persisted(), example_v2 + '\n')
        self.driver.write_text('0\n')
        self.assertEqual(cal.main(['load']), 0)
        self.assertEqual(self.driver.read_text(), example_v2 + '\n')
        self.assertEqual(cal.main(['save', example]), 0)
        self.assertEqual(self.get_persisted(), example + '\n')
        self.assertEqual(cal.main(['save', '0']), 0)
        self.assertEqual(self.driver.read_text(), '0\n')

    def test_v2_rollback_restores_full_directional_profile(self):
        self.seed_profile(example_v2 + '\n')
        self.driver.write_text(example_v2 + '\n')
        with patch.object(cal.os, 'replace', side_effect=OSError('read-only')), contextlib.redirect_stderr(StringIO()):
            self.assertEqual(cal.main(['save', example]), 1)
        self.assertEqual(self.driver.read_text(), example_v2 + '\n')
        self.assertEqual(self.get_persisted(), example_v2 + '\n')

    def test_failed_replace_rolls_back(self):
        self.seed_profile('0\n')
        with patch.object(cal.os, 'replace', side_effect=OSError('read-only')), contextlib.redirect_stderr(StringIO()):
            self.assertEqual(cal.main(['save', example]), 1)
        self.assertEqual(self.driver.read_text(), '0\n')
        self.assertEqual(self.get_persisted(), '0\n')
        self.assertFalse(list(self.tmp.glob('.gamepad-calibration.*')))

    def test_readonly_drive_fails_before_driver(self):
        self.seed_profile('0\n')
        with patch.object(cal.os, 'fsync', side_effect=OSError('read-only')), contextlib.redirect_stderr(StringIO()):
            self.assertEqual(cal.main(['save', example]), 1)
        self.assertEqual(self.driver.read_text(), '0\n')
        self.assertEqual(self.get_persisted(), '0\n')
        self.assertFalse(list(self.tmp.glob('.gamepad-calibration.*')))

    def test_malformed_input_has_no_side_effects(self):
        with contextlib.redirect_stderr(StringIO()):
            for profile in ('', '1', '0\n0', '0\x00', example + ' 1', '0' * 300, example_v2[:-2], example_v2 + ' 0', example_v2[:-1] + '-1'):
                self.assertEqual(cal.main(['save', profile]), 1)
        self.assertFalse(self.profile.exists())
        self.assertEqual(self.driver.read_text(), '0\n')

    def test_real_driver_rejection_keeps_old_file(self):
        self.seed_profile('0\n')
        with patch.object(cal, 'write_profile', side_effect=OSError('driver rejects values')), contextlib.redirect_stderr(StringIO()):
            self.assertEqual(cal.main(['save', example]), 1)
        self.assertEqual(self.get_persisted(), '0\n')
        self.assertEqual(self.driver.read_text(), '0\n')

    def test_reject_ram_backed_profile(self):
        self.data_failed.touch()
        with contextlib.redirect_stderr(StringIO()):
            self.assertEqual(cal.main(['save', example]), 1)
        self.assertFalse(self.profile.exists())
        self.assertEqual(self.driver.read_text(), '0\n')

    def test_missing_driver_fails_without_data_loss(self):
        self.driver.unlink()
        self.seed_profile(example)
        with contextlib.redirect_stderr(StringIO()):
            self.assertEqual(cal.main(['load']), 1)
            self.assertEqual(cal.main(['save', example]), 1)
        self.assertEqual(self.get_persisted(), example + '\n')

    def test_cold_boot_driver_present_after_first_attempt(self):
        self.assertEqual(cal.main(['save', example_v2]), 0)
        self.driver.unlink()
        def late_driver(_):
            self.driver.write_text('0\n')
        with patch.object(cal.time, 'sleep', side_effect=late_driver) as sleep:
            self.assertEqual(cal.main(['load', '--boot']), 0)
        self.assertEqual(sleep.call_count, 1)
        self.assertEqual(self.driver.read_text(), example_v2 + '\n')
        self.assertEqual(self.get_persisted(), example_v2 + '\n')

    def test_frontend_retry_after_boot_timeout_reapplies_existing_profile(self):
        self.seed_profile(example_v2 + '\n')
        self.driver.unlink()
        with patch.object(cal, 'BOOT_WAIT', 0), contextlib.redirect_stderr(StringIO()):
            self.assertEqual(cal.main(['load', '--boot']), 1)
        self.assertEqual(self.get_persisted(), example_v2 + '\n')
        self.driver.write_text('0\n')
        self.assertEqual(cal.main(['load', '--boot']), 0)
        self.assertEqual(self.driver.read_text(), example_v2 + '\n')
        with patch.object(cal, 'write_profile', side_effect=AssertionError('already active')):
            self.assertEqual(cal.main(['load', '--boot']), 0)

    def test_no_profile_does_not_touch_driver_or_create_file(self):
        with patch.object(cal, 'apply_saved', side_effect=AssertionError('untouched')):
            self.assertEqual(cal.main(['load', '--boot']), 0)
        self.assertEqual(self.driver.read_text(), '0\n')
        self.assertFalse(self.profile.exists())
        self.assertFalse(self.lock.exists())

    def test_relative_versions_and_cross_board_profile_refused(self):
        self.seed_profile(example)
        original = self.profile.read_bytes()
        self.sticks.write_text('1\n')
        with contextlib.redirect_stderr(StringIO()):
            self.assertEqual(cal.main(['load']), 1)
            self.assertEqual(cal.main(['save', '1' + example[1:]]), 1)
            self.assertEqual(cal.main(['save', '2' + example_v2[1:]]), 1)
        self.sticks.write_text('2\n')
        self.capabilities.write_text('2\n')
        with contextlib.redirect_stderr(StringIO()):
            self.assertEqual(cal.main(['load']), 1)
        self.assertEqual(self.profile.read_bytes(), original)
        self.assertEqual(self.driver.read_text(), '0\n')

    def test_driver_not_writing_profile_is_reported(self):
        self.seed_profile('0\n')
        with patch.object(cal, 'write_profile'), contextlib.redirect_stderr(StringIO()):
            self.assertEqual(cal.main(['save', example_v2]), 1)
        self.assertEqual(self.get_persisted(), '0\n')

    def test_boot_with_failed_data_mount_does_not_touch_driver(self):
        self.seed_profile(example_v2 + '\n')
        self.data_failed.touch()
        with patch.object(cal, 'apply_saved', side_effect=AssertionError('temporary data')):
            self.assertEqual(cal.main(['load', '--boot']), 0)

    def test_symlink_not_replaced_or_read(self):
        target = self.tmp / 'rogue-target'
        target.write_text(example)
        self.profile.symlink_to(target)
        with contextlib.redirect_stderr(StringIO()):
            self.assertEqual(cal.main(['load']), 1)
            self.assertEqual(cal.main(['save', example]), 1)
        self.assertTrue(self.profile.is_symlink())
        self.assertEqual(self.driver.read_text(), '0\n')


if __name__ == '__main__':
    unittest.main()
