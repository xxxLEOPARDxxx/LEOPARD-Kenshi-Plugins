"""Verify three compiled locales and actual vanilla/Dark skin resources (no UI control)."""
from pathlib import Path
import gettext,json,re,xml.etree.ElementTree as ET
here=Path(__file__).resolve().parent;mod=here.parent
keys=['Saved games','New save and load menu','No preview available',
      'Save/load window height, %',
      "Adjust the dialog height the next time it opens. The new menu fills about five sixths of the screen at 120%. With the native menu, 100% restores the original height.",
      'Search and sort saves, organize them in virtual folders and see details and a screenshot on the right. Includes HUD screenshots for manual saves, quicksaves and autosaves. Folders leave save files in place.']
browser=(mod/'SaveBrowser.h').read_text(encoding='utf-8')
browser+=(mod/'QuickSlots.h').read_text(encoding='utf-8-sig')
browser+=next(line for line in (mod/'UITweaks.cpp').read_text(encoding='utf-8').splitlines() if 'api->integer' in line and '"QuickSaveSlots"' in line)
keys+=sorted(set(re.findall(r'Tr\("([^"]+)"\)',browser)))
for language in ('en_GB','ru_RU','zh_CN'):
    with (mod/'locale'/language/'LC_MESSAGES/ui_tweaks.mo').open('rb') as f:catalog=gettext.GNUTranslations(f)
    for key in keys:
        assert key in catalog._catalog and catalog.gettext(key).strip(),(language,key)
        if language!='en_GB':assert catalog.gettext(key)!=key,(language,key)
source=(mod/'SavePreviews.h').read_text(encoding='utf-8')
assert 'setTextColour' not in source and 'setTextShadowColour' not in source,'theme colours must be inherited'
game=Path('D:/SteamLibrary/steamapps/common/Kenshi')
def resources(directory):
    result={}
    for folder in ('skins','templates'):
        for path in sorted((directory/folder).glob('*.xml')):
            for node in ET.parse(path).getroot().findall('Resource'):
                result[node.attrib['name']]=(node,path)
    return result
base=resources(game/'data/gui');report={}
for name,overrides in [('vanilla',{}),('Dark UI Advanced',resources(game/'mods/Dark UI Advanced/gui'))]:
    effective=base|overrides
    frame,frame_path=effective['Kenshi_FloatingPanelSkin'];template,text_path=effective['Kenshi_TextboxStandardText']
    widget=template.find('Widget');props={p.attrib['key']:p.attrib['value'] for p in widget.findall('Property')}
    assert frame.attrib.get('texture') and frame.findall('BasisSkin'),name
    assert props.get('FontName') and props.get('TextColour'),name
    empty,_=effective[widget.attrib['skin']]
    assert any(node.attrib.get('type') in ('SimpleText','EditText') for node in empty.findall('BasisSkin')),name
    required={'Kenshi_ScrollBarV','Kenshi_ListBoxEmpty','Kenshi_Button1','PanelEmpty','Kenshi_EditBox',
              'Kenshi_GenericTextBox','Kenshi_TickBoxSkin','ImageBox'}
    assert required<=set(effective),(name,required-set(effective))
    for mode in ('Save','Load'):
        layout=f'Kenshi_{mode}GamePanel.layout'
        path=game/'mods'/name/'gui/layout'/layout
        if not path.exists():path=game/'data/gui/layout'/layout
        root=ET.parse(path).find('Widget')
        children={n.get('name') for n in root.findall('Widget')}
        assert {'lbTitle','GamesList',mode+'Button','CancelButton'}<=children
        assert ({'SaveEditBox'} if mode=='Save' else {'ResetTickBox','lbResetSquadPosition'})<=children
        assert root.find('Widget/Widget[@name="InfoPanel"]') is not None
    report[name]={'frame':str(frame_path),'text_template':str(text_path),
                  'font':props['FontName'],'text_colour':props['TextColour'],'frame_size':frame.attrib['size']}
out=here/'_generated';out.mkdir(exist_ok=True)
(out/'save-preview-skin-contract.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print(f'PASS preview text: {len(keys)*3} compiled translations; vanilla + Dark XML frame/font/text-area/palette inheritance')
