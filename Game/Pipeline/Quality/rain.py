"""Only the rain material of ../Ultra/storm.py, without the lightning and the sky. Run after a change to M_Downpour."""
import os
here = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Ultra', 'storm.py')
exec(compile(open(here, encoding='utf-8').read().split("mat = fresh('M_Bolt')")[0], here, 'exec'))
print('RAIN DONE')
