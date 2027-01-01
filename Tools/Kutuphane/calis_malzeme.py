exec(open(__import__('unreal').SystemLibrary.get_project_directory() + 'Tools/Kutuphane/malzeme.py', encoding='utf-8').read())
try: hepsi_kur()
except Exception: RAPM.append(traceback.format_exc())
print(json.dumps(RAPM, ensure_ascii=False))
