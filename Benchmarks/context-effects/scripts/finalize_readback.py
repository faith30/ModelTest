import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
import build_assets as a
a.hero()
exec(compile((Path(__file__).parent/'readback.py').read_text(encoding='utf8-sig'),str(Path(__file__).parent/'readback.py'),'exec'))
