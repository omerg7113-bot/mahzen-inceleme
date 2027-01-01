# Ayri islemde calisir: tabelalar icin Turkce harfli cevrimdisi yazi tipi
import unreal as u, traceback
try:
    f=u.TrueTypeFontFactory(); d=f.get_editor_property('import_options').get_editor_property('data'); print('FONTVERI',d.export_text())
    d.import_text('(FontName="Arial Narrow",Height=72.000000,bEnableAntialiasing=True,bEnableBold=True,CharacterSet=FontICS_Default,Chars=" ABCÇDEFGĞHIİJKLMNOÖPQRSŞTUÜVWXYZabcçdefgğhıijklmnoöpqrsştuüvwxyz0123456789.,:;!?-+/()%&#*=",bCreatePrintableOnly=False,ForegroundColor=(R=1,G=1,B=1,A=1),TexturePageWidth=1024,TexturePageMaxHeight=1024,XPadding=4,YPadding=4,Kerning=0,bUseDistanceFieldAlpha=True,DistanceFieldScaleFactor=8,DistanceFieldScanRadiusScale=1.0)')
    f.get_editor_property('import_options').set_editor_property('data',d); print('FONTVERI2',f.get_editor_property('import_options').get_editor_property('data').export_text()[:300])
    a=u.AssetToolsHelpers.get_asset_tools().create_asset('F_KK_Tabela','/Game/Mahzen/Karakol',u.Font,f); print('FONT',a,u.EditorAssetLibrary.save_loaded_asset(a) if a else None)
except Exception: print('FONT hata',traceback.format_exc()[-900:])
