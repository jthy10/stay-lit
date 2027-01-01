"""Bring in the campaign's film music and scene sounds. UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path> -nullrhi.
Score/*.ogg -> /Game/Night/Story/Score, Sfx/*.ogg -> /Game/Night/Story/Sfx, Pz/*.ogg -> /Game/Night/Maps/Audio. SCORE_KIND=Pz brings in only those. Replaces what is there. To swap one cue: put another file with
the same name in place (score_cut.py makes them), run this with SCORE_ONLY=Home in the environment, and correct its length in Score.cpp's table."""
import glob, os, unreal as ue
HERE=os.path.dirname(os.path.abspath(__file__)); n_in=bad=0; only=set(filter(None,os.environ.get("SCORE_ONLY","").split(",")))
LOOPS={"TownCalm","TownTense","TownFight","HillTense","HillFight","TowerTense","TowerFight","BossA","BossB","RestLonely","RestDark","RestHotel","Low",
 "DialTone","RainWindow","PubRoom","PubSong","StreetHum","StationRoom","WindPines","FireBig","StoveFire","ZapppHum","Rotor","RotorFar","HotelAir","HotelAlarm","CityWet"}
for kind,quality in (("Score",50),("Sfx",45),("Pz",45)): # Pz: Patient Zero's own sounds, they live with the other bosses' sounds
    base="/Game/Night/Maps/Audio" if kind=="Pz" else "/Game/Night/Story/"+kind
    for f in sorted(glob.glob(HERE+"/"+kind+"/*.ogg")):
        n=os.path.basename(f)[:-4]
        if only and n not in only or os.environ.get("SCORE_KIND",kind)!=kind: continue
        t=ue.AssetImportTask(); t.filename=f; t.destination_path=base; t.destination_name=n; t.automated=t.replace_existing=t.save=True
        ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]); s=ue.EditorAssetLibrary.load_asset(base+"/"+n)
        if not s: bad+=1; ue.log_error("SCORE FAILED "+n); continue
        s.set_editor_property("looping",n in LOOPS)
        for p,v in (("compression_quality",quality),("virtualization_mode",ue.VirtualizationMode.PLAY_WHEN_SILENT)):
            try: s.set_editor_property(p,v)
            except Exception as e: ue.log_warning("SCORE %s: %s"%(n,e))
        ue.EditorAssetLibrary.save_loaded_asset(s); n_in+=1
        ue.log("SCORE IN %s/%s %.2f s loop %s channels %s"%(kind,n,s.get_editor_property("duration"),s.get_editor_property("looping"),s.get_editor_property("num_channels")))
ue.log("SCORE COMPLETE %d in, %d failed"%(n_in,bad))
