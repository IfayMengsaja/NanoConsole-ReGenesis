#!/usr/bin/env python3
import importlib.util, pathlib, unittest
spec=importlib.util.spec_from_file_location('profile_memory',pathlib.Path(__file__).with_name('profile-memory.py'));m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
class Tests(unittest.TestCase):
    def test_mem(self):self.assertEqual(m.parse_system('MemTotal: 3800000 kB\nMemAvailable: 900000 kB\n'),(3800000,900000))
    def test_multi(self):self.assertEqual(m.parse_processes('** MEMINFO in pid 1 [com.test] **\n TOTAL PSS: 10,000 TOTAL RSS: 20\n** MEMINFO in pid 2 [com.test:jogo] **\n TOTAL PSS: 900000\n** MEMINFO in pid 3 [com.testfake] **\n TOTAL PSS: 999\n','com.test'),(2,910000))
    def test_missing(self):
        with self.assertRaises(ValueError):m.parse_processes('No process found','com.test')
    def test_ambiguous(self):
        with self.assertRaises(ValueError):m.parse_processes('** MEMINFO in pid 1 [com.test] **\n TOTAL PSS: 100\n TOTAL PSS: 200\n','com.test')
    def test_bad_system(self):
        with self.assertRaises(ValueError):m.parse_system('MemTotal: 100 kB\nMemAvailable: 200 kB')
if __name__=='__main__':unittest.main()
