"""Build the PJ-393-8P enclosure fit STEP from the archived supplier model."""
from pathlib import Path
import FreeCAD
import Part

MODELS = Path(__file__).resolve().parent/'models'
source = Part.read(str(MODELS/'PJ-393-8P.step'))
assert len(source.Solids)==19
retained=[]
excluded=[]
for b in source.Solids:
    q=b.BoundBox
    if abs(q.XMin-3.1215)<.002 and abs(q.XMax-5.1978)<.002 and abs(q.ZMin-3.5)<.002:
        excluded.append(b)
    else:
        retained.append(b)
assert len(excluded)==1
result=Part.makeCompound(retained)
assert result.isValid()
result.exportStep(str(MODELS/'PJ-393-8P-fit.step'))
assert len(Part.read(str(MODELS/'PJ-393-8P-fit.step')).Solids)==18
