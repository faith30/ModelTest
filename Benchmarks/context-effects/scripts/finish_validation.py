import unreal as u,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
import build_assets as a
bp=u.load_asset('/Game/Characters/Heroes/Mannequin/Animations/AnimModifiers/FootstepEffectTagModifier')
a.B.set_blueprint_variable_instance_editable(bp,'Effect In',True)
a.B.set_blueprint_variable_instance_editable(bp,'NotifyTrackName',True)
a.finish(bp)
exec(compile((Path(__file__).parent/'build_validation.py').read_text(encoding='utf8'),str(Path(__file__).parent/'build_validation.py'),'exec'))
