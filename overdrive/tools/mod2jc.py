#!/usr/bin/env python3
"""jagmusic.py with a correction; same arguments, JAGTOOLS = the jaguar-tools folder.
In jagmusic.py of 20261224-0930 Song.wait() takes the last longword of a NOTE or PITCH event (the step, below $1000000)
for a WAIT event and adds the ticks to it: the wait is lost and the pitch changes. Pinning after these events makes
wait() start a new event. Can go when the toolkit is corrected (harmless until then and after)."""
import os, sys
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(os.environ.get('JAGTOOLS', Path(__file__).resolve().parents[2] / 'sdk/jaguar-tools')) / 'tools'))
import jagmusic

for name in ('note', 'pitch'):
    def fixed(self, *a, _old=getattr(jagmusic.Song, name), **k):
        _old(self, *a, **k)
        self._pinned = True
    setattr(jagmusic.Song, name, fixed)
if __name__ == '__main__':
    sys.exit(jagmusic.main())
