import json
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile

binary = str(Path(sys.argv[1]).resolve())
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
    def cli(*args):
        return subprocess.run([binary, *args], cwd=root, capture_output=True, timeout=10)

    assert b'opsi inspect' in cli().stdout
    assert b'opsi export' in cli('--help').stdout
    assert cli('--version').returncode == 0
    assert cli('export').returncode == 1
    assert cli('export', archive, '--only', 'missing').returncode == 1
    assert json.loads(cli('inspect', archive, '--json').stdout)['counts'] == {
        'chats': 1, 'memories': 1, 'projects': 1, 'skills': 2, 'other': 1}
    assert not (root / 'Opsi.zip').exists()
    assert cli('export', archive, '--only', 'chats,memories').returncode == 0
    with zipfile.ZipFile(root / 'Opsi.zip') as z:
        assert 'Chats/00001.md' in z.namelist()
        assert 'Memories/00001.md' in z.namelist()
        assert not any('users.json' in n or 'Skills/' in n or 'Projects/' in n for n in z.namelist())
    assert cli('export', archive).returncode == 1
    result = cli('export', archive, '-o', 'my backup.zip', '--json')
    assert json.loads(result.stdout)['saved'] == str(root / 'my backup.zip')
    assert 'error' in json.loads(cli('inspect', 'absent.zip', '--json').stderr)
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
