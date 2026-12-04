import pathlib, subprocess, tempfile, struct, unittest
from fixtures.make_runtime import build, mov, adr
from fixtures.make_exec import build as make_exec
ROOT=pathlib.Path(__file__).resolve().parents[1]
SVC=0xd4000fe1
class NativeTests(unittest.TestCase):
    def run_guest(self,data,ok=True,contains=''):
        with tempfile.TemporaryDirectory() as td:
            p=pathlib.Path(td)/'test.macho'; p.write_bytes(data)
            result=subprocess.run([str(ROOT/'build/guest'),str(p)],capture_output=True,text=True,timeout=5)
        self.assertEqual(result.returncode,0 if ok else 1,result.stdout+result.stderr)
        self.assertIn(contains,result.stdout if ok else result.stderr)
    def test_hello(self): self.run_guest(build(),contains="Guest output: 'Hello from ARM64!\\n'")
    def test_result(self): self.run_guest(make_exec(),contains='x0=42; instructions=6')
    def test_version(self): self.run_guest(build([mov(8,3),SVC,0xd65f03c0]),contains='x0=1')
    def test_unknown(self): self.run_guest(build([mov(8,99),SVC]),False,'Unsupported guest service')
    def test_bad_pointer(self): self.run_guest(build([mov(0,0),mov(1,1),mov(8,1),SVC]),False,'Invalid guest output pointer')
    def test_limit(self): self.run_guest(build([0x14000000]),False,'Instruction limit')
    def test_output_limit(self): self.run_guest(build([adr(0,0x1000),mov(1,4097),mov(8,1),SVC]),False,'output limit')
    def test_darwin(self): self.run_guest(build([0xd4001001]),False,'Unsupported ARM64')
    def test_truncated(self): self.run_guest(build()[:100],False,'Invalid command table')
    def test_dynamic(self):
        data=bytearray(build());struct.pack_into('<I',data,24,4);self.run_guest(data,False,'Dynamic executables')
    def test_wx(self):
        data=bytearray(build());struct.pack_into('<II',data,32+56,7,7);self.run_guest(data,False,'Invalid segment permissions')
    def test_write_text(self): self.run_guest(build([adr(1,0),0xf9000020,0xd65f03c0]),False,'Guest memory access denied')
    def test_execute_data(self): self.run_guest(build([0x14000400]),False,'Invalid instruction address')
    def test_bad_exit(self): self.run_guest(build([mov(0,256),mov(8,2),SVC]),False,'Invalid guest exit status')
    def test_cumulative_output_limit(self): self.run_guest(build([adr(0,0x1000),mov(1,4096),mov(8,1),SVC,adr(0,0xff0),mov(1,1),SVC]),False,'output limit')
