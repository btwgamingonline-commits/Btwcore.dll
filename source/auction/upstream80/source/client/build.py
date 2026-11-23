from pathlib import Path
import subprocess,sys
r=Path(__file__).resolve().parents[2]
subprocess.run([sys.executable,'-m','ziglang','cc','-shared','-target','x86_64-windows-gnu','-DBTW_AUCTION_BUILD','-O2','-s',str(r/'source/client/BTWAuction.c'),'-o',str(r/'client/BTWAuction.dll')],check=True)
print(r/'client/BTWAuction.dll')
