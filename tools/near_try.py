# (scratch, Stage 996) the objects a train would have taken at a time, the old way or the new
import json, os, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ci
how, sha, when, cache, here = sys.argv[1:]
def lookup(path):
    got = json.loads(ci.gh("api", path.replace("per_page=30", "per_page=100")))
    if "artifacts" in got:
        got["artifacts"] = sorted((a for a in got["artifacts"] if a["created_at"] < when), key=lambda a: a["created_at"], reverse=True)[:30]
    return got
files = lambda: ci.trees_of([sha])[sha]
kw = {"here": files} if how == "new" else {"trees": lambda shas: {}, "here": files}
print(how, ci.objects_take("land/train", sha, "core", cache, lookup=lookup, own="1", **kw))
