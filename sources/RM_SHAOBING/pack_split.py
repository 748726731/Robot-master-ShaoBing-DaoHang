import os

EXCLUDE_DIRS = {
    '.cmsis', 'Drivers', 'Middlewares', 'MDK-ARM', 'EWARM',
    'build', 'Debug', 'Release', '.git', '.eide', '.vscode'
}
EXCLUDE_PATH_PARTS = {
    os.path.normpath('components/algorithm/Include'),
}
EXCLUDE_FILES = {
    'oledfont.h', 'license.txt', 'pack_all.py', 'pack_split.py',
    'project_all.txt', 'repomix-output.xml'
}
INCLUDE_EXTS = {'.c', '.h', '.cpp', '.hpp', '.txt', '.md'}
MAX_CHUNK_BYTES = 80 * 1024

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
    return os.path.normpath(os.path.join(rel_root, d)) in EXCLUDE_PATH_PARTS

files_list = []
for root, dirs, files in os.walk('.'):
    rel_root = os.path.relpath(root, '.')
    dirs[:] = sorted([d for d in dirs if not should_skip_dir(rel_root, d)])
    for f in sorted(files):
        if f in EXCLUDE_FILES or f.startswith('project_part'):
            continue
        if os.path.splitext(f)[1].lower() in INCLUDE_EXTS:
            files_list.append(os.path.normpath(os.path.join(rel_root, f)))

part = 1
current_buf = []
current_size = 0

def flush_part():
    global part, current_buf, current_size
    if not current_buf:
        return
    fname = f'project_part{part}.txt'
    with open(fname, 'w', encoding='utf-8') as out:
        out.write(''.join(current_buf))
    print(f'生成 {fname} ({os.path.getsize(fname)/1024:.1f} KB)')
    part += 1
    current_buf = []
    current_size = 0

tree_str = "=== PROJECT FILES ===\n" + "\n".join(files_list) + "\n\n"
current_buf.append(tree_str)
current_size += len(tree_str.encode('utf-8'))

for p in files_list:
    block = f"\n{'='*50}\nFILE: {p}\n{'='*50}\n" + read_smart(p)
    block_size = len(block.encode('utf-8'))
    if current_size + block_size > MAX_CHUNK_BYTES and current_buf:
        flush_part()
    current_buf.append(block)
    current_size += block_size

flush_part()
print(f"全部打包完成！共 {len(files_list)} 个文件，切分为 {part - 1} 份。")
