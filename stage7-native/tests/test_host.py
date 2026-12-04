import pathlib, subprocess, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class HostTests(unittest.TestCase):
    def run_host(self,*names):
        return subprocess.run([str(ROOT/'build/selftest'),*(str(ROOT/'fixtures'/n) for n in names)],capture_output=True,text=True,timeout=5)
    def test_correct_fixtures(self):
        r=self.run_host('standalone.macho','hello.macho');self.assertEqual(r.returncode,0,r.stderr);self.assertEqual(r.stdout.count('PASS'),2)
    def test_wrong_order(self):
        r=self.run_host('hello.macho','standalone.macho');self.assertEqual(r.returncode,1);self.assertEqual(r.stdout.count('FAIL'),2)
    def test_missing_file(self):
        r=self.run_host('missing.macho','hello.macho');self.assertEqual(r.returncode,2)
    def test_wrong_second_fixture(self):
        r=self.run_host('standalone.macho','standalone.macho');self.assertEqual(r.returncode,1);self.assertIn('Runtime demo: FAIL',r.stdout)
