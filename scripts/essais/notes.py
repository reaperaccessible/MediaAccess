"""Append a line to the crossfade memory (before 'How to apply') and optionally to the plan.
py notes.py memory "text"   |   py notes.py plan "text" """
import sys
MEM = r'C:\Claude\MediaAccess\Mémoire\project_mediaaccess_fondu_enchaine.md'
PLAN = r'C:\Claude\MediaAccess\docs\PLAN_FONDU_ENCHAINE.md'
what, text = sys.argv[1], sys.argv[2]
if what == 'memory':
    b = open(MEM, encoding='utf-8').read()
    assert '**How to apply:**' in b
    b = b.replace('**How to apply:**', text + '\n\n**How to apply:**')
    open(MEM, 'w', encoding='utf-8').write(b)
else:
    b = open(PLAN, encoding='utf-8').read().rstrip('\n')
    open(PLAN, 'w', encoding='utf-8').write(b + '\n\n' + text + '\n')
print('ok')
