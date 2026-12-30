import os

CONTENT_ID = "IV0000-BREW00999_00-RAYLIB2DTEST0000"

files_list = []


def add_dir_xml(disk_path, gp4_path):
    xml_out = ""
    entries = sorted(os.listdir(disk_path))
    for name in entries:
        full_disk = os.path.join(disk_path, name)
        full_gp4 = f"{gp4_path}/{name}" if gp4_path else name
        if os.path.isdir(full_disk):
            xml_out += f'    <dir targ_name="{name}">\n'
            xml_out += add_dir_xml(full_disk, full_gp4)
            xml_out += "    </dir>\n"
        elif os.path.isfile(full_disk):
            files_list.append((full_gp4, full_disk))
            xml_out += f'      <file targ_name="{name}" />\n'
    return xml_out


root_xml = ""
# Adiciona pastas obrigatórias e assets
for folder in ["sce_sys", "sce_module", "assets"]:
    if os.path.isdir(folder):
        root_xml += f'    <dir targ_name="{folder}">\n'
        root_xml += add_dir_xml(folder, folder)
        root_xml += "    </dir>\n"

# Adiciona eboot.bin na raiz
if os.path.isfile("eboot.bin"):
    files_list.append(("eboot.bin", "eboot.bin"))
    root_xml += '    <file targ_name="eboot.bin" />\n'

files_xml = "\n".join(
    f'    <file targ_path="{t}" orig_path="{o}" />' for t, o in files_list
)

gp4 = f"""<?xml version="1.0" encoding="utf-8" standalone="yes"?>
<psproject fmt="gp4" version="1000">
  <volume>
    <volume_type>pkg_ps4_app</volume_type>
    <volume_id>PS4VOLUME</volume_id>
    <volume_ts>2026-12-27 00:00:00</volume_ts>
    <package content_id="{CONTENT_ID}" passcode="00000000000000000000000000000000" storage_type="bd50" />
    <chunk_info chunk_count="1" scenario_default="0">
      <chunks>
        <chunk id="0" layer_no="0" label="Chunk #0" />
      </chunks>
      <scenarios default_id="0">
        <scenario id="0" type="sp" initial_chunk_count="1" label="Scenario #0">0</scenario>
      </scenarios>
    </chunk_info>
  </volume>
  <files img_no="0">
{files_xml}
  </files>
  <rootdir>
{root_xml}  </rootdir>
</psproject>
"""

with open("pkg.gp4", "w", encoding="utf-8") as f:
    f.write(gp4)
print("pkg.gp4 gerado com sucesso! Total de arquivos:", len(files_list))