"""Link-only regression for function-granular STM8 archives; no target execution."""

from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from archive_stm8 import build_archive, object_layout, split_object


class ArchiveTests(unittest.TestCase):
    def test_selective_itc_link_and_complete_api(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            original = directory / 'stm8l15x_itc.c.rel'
            flags = ['-mstm8', '--model-medium', '--std-c99', '--opt-code-size',
                     '-DSTM8L05X_LD_VL', '-I' + str(ROOT / 'third_party/stm8l/inc'),
                     '-I' + str(ROOT / 'src/platform/stm8')]
            subprocess.run(['sdcc', *flags, '-c', str(ROOT / 'third_party/stm8l/src/stm8l15x_itc.c'),
                            '-o', str(original)], check=True)
            archive = directory / 'stm8l_drivers.lib'
            build_archive(archive, [original], 'sdar', 'sdasstm8')
            members = subprocess.check_output(['sdar', '-t', str(archive)], text=True).splitlines()
            self.assertEqual(len(members), 5)
            self.assertNotIn(original.name, members)
            fixture = directory / 'fixture.c'
            fixture.write_text('#include "stm8l15x.h"\nvolatile unsigned char status;\n'
                               'void main(void) { status = ITC_GetCPUCC(); for (;;) {} }\n')
            image = directory / 'selective.ihx'
            subprocess.run(['sdcc', *flags, str(fixture), str(archive), '-o', str(image)], check=True)
            text = image.with_suffix('.map').read_text()
            self.assertIn('_ITC_GetCPUCC', text)
            self.assertNotIn('_ITC_DeInit', text)
            self.assertNotIn('_ITC_GetSoftwarePriority', text)
            fixture.write_text('#include "stm8l15x.h"\nvolatile unsigned char status;\n'
                               'void main(void) { status = ITC_GetSoftIntStatus(); for (;;) {} }\n')
            image = directory / 'transitive.ihx'
            subprocess.run(['sdcc', *flags, str(fixture), str(archive), '-o', str(image)], check=True)
            text = image.with_suffix('.map').read_text()
            self.assertIn('_ITC_GetSoftIntStatus', text)
            self.assertIn('_ITC_GetCPUCC', text)
            self.assertNotIn('_ITC_DeInit', text)
            fixture.write_text('#include "stm8l15x.h"\n'
                               'typedef void (*Entry)(void);\n'
                               'const Entry entries[] = {'
                               '(Entry)ITC_GetCPUCC, (Entry)ITC_DeInit, '
                               '(Entry)ITC_GetSoftIntStatus, (Entry)ITC_GetSoftwarePriority, '
                               '(Entry)ITC_SetSoftwarePriority};\n'
                               'volatile Entry entry; void main(void) { entry = entries[0]; for (;;) {} }\n')
            image = directory / 'complete.ihx'
            subprocess.run(['sdcc', *flags, str(fixture), str(archive), '-o', str(image)], check=True)
            for name in object_layout(original)[1]:
                self.assertIn(name, image.with_suffix('.map').read_text())
            parts = split_object(original, directory, 'sdasstm8')
            cpu = next(path for path in parts if '_ITC_GetCPUCC' in path.name)
            self.assertEqual(object_layout(cpu)[0]['CODE'], 3)
            self.assertIn('8A 84 81', cpu.read_text())
            build_archive(archive, [original], 'sdar', 'sdasstm8')
            self.assertEqual(members, subprocess.check_output(['sdar', '-t', str(archive)], text=True).splitlines())

    def test_constants_are_selected_by_reference(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            original = directory / 'stm8l15x_clk.c.rel'
            flags = ['-mstm8', '--model-medium', '--std-c99', '--opt-code-size',
                     '-DSTM8L05X_LD_VL', '-I' + str(ROOT / 'third_party/stm8l/inc'),
                     '-I' + str(ROOT / 'src/platform/stm8')]
            subprocess.run(['sdcc', *flags, '-c', str(ROOT / 'third_party/stm8l/src/stm8l15x_clk.c'),
                            '-o', str(original)], check=True)
            archive = directory / 'stm8l_drivers.lib'
            build_archive(archive, [original], 'sdar', 'sdasstm8')
            fixture = directory / 'fixture.c'
            for name, body, constants in (
                ('divider', 'CLK_SYSCLKDivConfig(CLK_SYSCLKDiv_1);', False),
                ('frequency', 'frequency = CLK_GetClockFreq();', True),
            ):
                fixture.write_text('#include "stm8l15x.h"\nvolatile unsigned long frequency;\n'
                                   'void main(void) { ' + body + ' for (;;) {} }\n')
                image = directory / (name + '.ihx')
                subprocess.run(['sdcc', *flags, str(fixture), str(archive), '-o', str(image)], check=True)
                text = image.with_suffix('.map').read_text()
                self.assertEqual('_SYSDivFactor' in text, constants)
                self.assertNotIn('_CLK_DeInit', text)

    def test_rejects_initialized_ram(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            source = directory / 'unsupported.rel'
            source.write_text('A INITIALIZED size 1 flags 0 addr 0\n')
            with self.assertRaisesRegex(ValueError, 'Initialization/RAM'):
                split_object(source, directory, 'sdasstm8')


if __name__ == '__main__':
    if any(shutil.which(tool) is None for tool in ('sdcc', 'sdar', 'sdasstm8')):
        raise SystemExit('SDCC STM8 tools are required for this explicit target link test')
    unittest.main()