import json,sys
from collections import Counter
from pathlib import Path
before,after=(json.loads(Path(x).read_text()) for x in sys.argv[1:])
def key(item):
    return (item["type"],item["severity"],item["description"],tuple(sorted((i["description"],i["pos"]["x"],i["pos"]["y"]) for i in item["items"])))
for group in ("violations","unconnected_items"):
    a,b=(Counter(map(key,report[group])) for report in (before,after))
    for sign,delta in (("added",b-a),("removed",a-b)):
        print(group, sign, sum(delta.values()))
        for item,count in delta.items():
            print(count,item)
