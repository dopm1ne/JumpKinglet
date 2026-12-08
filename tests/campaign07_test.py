import subprocess
import sys
import tempfile
from pathlib import Path

with tempfile.TemporaryDirectory() as temp:
    output = Path(temp) / "campaign.pack"
    subprocess.run([sys.executable, sys.argv[1], output], check=True)
    subprocess.run([sys.argv[2], output], check=True)
