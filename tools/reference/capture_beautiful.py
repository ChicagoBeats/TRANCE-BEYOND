import sys; sys.path.insert(0,'.')
from cap import run
SET="document.getElementById('bank').value=7;fillCat(7);document.getElementById('fcat').value=%d;document.getElementById('seed').value=%d;gen();"
jobs=[(f'b{f}_s{s}',SET%(f,s),['a'],5.5,2.5) for f in range(6) for s in (7,12345)]
run(jobs,'cap_b')
