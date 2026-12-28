import collections,sys,pcbnew as p
def snapshot(path):
 b=p.LoadBoard(path)
 def pt(q):return q.x,q.y
 def identity(f):return f.GetReference(),pt(f.GetPosition()),f.GetOrientationDegrees(),f.GetLayer()
 pads=collections.Counter((f.GetReference(),a.GetNumber(),a.GetNetname(),pt(a.GetPosition())) for f in b.GetFootprints() for a in f.Pads())
 areas=collections.Counter((z.GetZoneName(),tuple(z.GetLayerSet().Seq()),tuple(tuple(pt(z.Outline().Outline(i).CPoint(j)) for j in range(z.Outline().Outline(i).PointCount())) for i in range(z.Outline().OutlineCount()))) for z in b.Zones() if z.GetIsRuleArea())
 outline=collections.Counter((d.GetShape(),pt(d.GetStart()),pt(d.GetEnd())) for d in b.GetDrawings() if isinstance(d,p.PCB_SHAPE) and d.GetLayer()==p.Edge_Cuts)
 return (collections.Counter(map(identity,b.GetFootprints())),pads,areas,outline)
base,candidate=map(snapshot,sys.argv[1:])
for name,a,b in zip(('placements','pad assignments','rule area geometry','edge cuts'),base,candidate):
 print(name,a==b)
 assert a==b,name
