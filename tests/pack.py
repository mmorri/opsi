import json
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile

binary = sys.argv[1]
with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    archive = root / 'export.zip'
    output = root / 'result.zip'
    chat = [{'name':'Jardin', 'chat_messages':[{'sender':'human','content':[{'type':'text','text':'Café'}]}]}]
    with zipfile.ZipFile(archive, 'w') as z:
        z.writestr('conversations.json', json.dumps(chat))
        z.writestr('memories.json', json.dumps({'memories':['Tea']}))
        z.writestr('projects.json', '[{"name":"A"}]')
        z.writestr('garden/SKILL.md', '# Garden')
        z.writestr('garden/lib/help.txt', 'help')
        z.writestr('../users.json', '{}')
    def pack():
        return subprocess.run([binary,'pack',output,archive,'--json'],capture_output=True,timeout=10)
    result = pack()
    assert result.returncode == 0, result.stderr
    with zipfile.ZipFile(output) as z:
        assert 'Café' in z.read('Chats/00001.md').decode()
        assert z.read('Memories/00001.md') == b'Tea'
        assert 'Projects/00001.md' in z.namelist()
        assert 'Originals/Skills/1/garden/lib/help.txt' in z.namelist()
        assert all('..' not in n.split('/') for n in z.namelist())
    data = output.read_bytes()
    assert pack().returncode == 1 and output.read_bytes() == data
    output.unlink()
    with zipfile.ZipFile(archive,'w') as z:
        z.writestr('conversations.json','broken')
    assert pack().returncode == 1 and not output.exists()
