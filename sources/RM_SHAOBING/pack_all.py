import os

EXCLUDE_DIRS = {
    '.cmsis', 'Drivers', 'Middlewares', 'MDK-ARM', 'EWARM',
    'build', 'Debug', 'Release', '.git', '.eide', '.vscode'
}
EXCLUDE_PATH_PARTS = {
    os.path.normpath('components/algorithm/Include'),
}
EXCLUDE_FILES = {'oledfont.h', 'project_all.txt', 'pack_all.py', 'repomix-output.xml'}
INCLUDE_EXTS = {'.c', '.h', '.cpp', '.hpp', '.txt', '.md'}

def read_smart(path):
    with open(path, 'rb') as f:
        raw = f.read()
    for enc in ('utf-8-sig', 'gb18030'):
        try:
            return raw.decode(enc)
        except UnicodeDecodeError:
            continue
    return raw.decode('utf-8', errors='replace')

def should_skip_dir(rel_root, d):
    if d in EXCLUDE_DIRS:
        return True
    rel_path = os.path.normpath(os.path.join(rel_root, d))
    return rel_path in EXCLUDE_PATH_PARTS

files_list = []
for root, dirs, files in os.walk('.'):
    rel_root = os.path.relpath(root, '.')
    dirs[:] = sorted([d for d in dirs if not should_skip_dir(rel_root, d)])
    for f in sorted(files):
        if f in EXCLUDE_FILES:
            continue
        if os.path.splitext(f)[1].lower() in INCLUDE_EXTS:
            files_list.append(os.path.normpath(os.path.join(rel_root, f)))

with open('project_all.txt', 'w', encoding='utf-8') as out:
    out.write("=== PROJECT FILES ===\n")
    for p in files_list:
        out.write(f"{p}\n")
    out.write("\n=== FILE CONTENTS ===\n")
    for p in files_list:
        out.write(f"\n{'='*50}\nFILE: {p}\n{'='*50}\n")
        out.write(read_smart(p))

size_kb = os.path.getsize('project_all.txt') / 1024
print(f"打包完成：共 {len(files_list)} 个文件，大小 {size_kb:.1f} KB -> project_all.txt")
