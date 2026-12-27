// Script de Ableton Live (Python). @COLA@ se cambia por la carpeta compartida al instalarlo.
static const char* const ABLETON_SCRIPT = R"PY(# Ghost Melodys para Ableton Live: crea las pistas que envia el plugin.
# Se activa una vez en Preferencias > Link, Tempo y MIDI > Superficie de control > GhostMelodys.
from __future__ import absolute_import, print_function
import io, json, os
import Live
from _Framework.ControlSurface import ControlSurface

QUEUE = u"@COLA@"
if QUEUE.startswith(u"@"):  # carpeta copiada a mano: busca sola donde escribe el plugin
    QUEUE = os.path.join(os.environ.get("APPDATA") or os.path.expanduser("~/Library"), "DJAMP", "GhostMelodys", "ableton")


def create_instance(c_instance):
    return GhostMelodys(c_instance)


class GhostMelodys(ControlSurface):

    def __init__(self, c_instance):
        super(GhostMelodys, self).__init__(c_instance)
        self._ticks = 0
        self._work = []
        self.show_message("Ghost Melodys conectado")
        self.schedule_message(5, self._tick)

    def _tick(self):  # cada medio segundo; un paso por vuelta para no bloquear Live
        try:
            if self._work:
                self._work.pop(0)()
            elif self._ticks % 5 == 0:
                self._look()
        except Exception as e:
            self.log_message("GhostMelodys: %r" % (e,))
        self._ticks += 1
        self.schedule_message(5 if not self._work else 2, self._tick)

    def _look(self):
        if not os.path.isdir(QUEUE):
            return
        if self._ticks % 20 == 0:
            with io.open(os.path.join(QUEUE, u"conectado.txt"), "w", encoding="utf-8") as f:
                f.write(u"%d" % self._ticks)
        path = os.path.join(QUEUE, u"idea.json")
        if not os.path.isfile(path):
            return
        with io.open(path, encoding="utf-8") as f:
            job = json.loads(f.read())
        os.remove(path)
        self._work.append(lambda: self._start(job))
        for t in job["tracks"]:
            self._work.append(lambda t=t: self._track(t, job["beats"]))
        self._work.append(lambda: self.show_message("Ghost Melodys: pistas creadas"))

    def _start(self, job):
        s = self.song()
        s.tempo = max(20.0, min(999.0, float(job["tempo"])))
        s.signature_numerator = int(job["num"])
        s.signature_denominator = int(job["den"])
        self._scene = next((i for i in range(len(s.scenes)) if all(not t.clip_slots[i].has_clip for t in s.tracks if t.has_midi_input or t.has_audio_input)), None)
        if self._scene is None:
            s.create_scene(-1)
            self._scene = len(s.scenes) - 1

    def _track(self, t, beats):
        s = self.song()
        if t.get("wav"):
            s.create_audio_track(-1)
            track = s.tracks[-1]
            track.name = t["name"]
            slot = track.clip_slots[self._scene]
            if hasattr(slot, "create_audio_clip"):  # Live 12.0.5 o posterior
                slot.create_audio_clip(t["wav"])
                slot.clip.name = t["name"]
            else:
                track.name = t["name"] + u" (arrastra el audio desde el plugin)"
            return
        s.create_midi_track(-1)
        track = s.tracks[-1]
        track.name = t["name"]
        slot = track.clip_slots[self._scene]
        slot.create_clip(float(beats))
        clip = slot.clip
        clip.name = t["name"]
        notes = t["notes"]
        if hasattr(clip, "add_new_notes"):
            clip.add_new_notes(tuple(Live.Clip.MidiNoteSpecification(pitch=int(n[0]), start_time=float(n[1]), duration=float(n[2]), velocity=float(n[3])) for n in notes))
        else:
            clip.set_notes(tuple((int(n[0]), float(n[1]), float(n[2]), int(n[3]), False) for n in notes))
        if t.get("vst"):
            browser = self.application().browser
            item = self._find(browser.plugins, t["vst"].lower(), 0)
            if item is not None:
                s.view.selected_track = track
                browser.load_item(item)

    def _find(self, parent, name, depth):
        for item in parent.children:
            if item.is_loadable and item.name.lower().replace(".vst3", "") == name:
                return item
        if depth < 4:
            for item in parent.children:
                if item.is_folder or not item.is_loadable:
                    found = self._find(item, name, depth + 1)
                    if found is not None:
                        return found
        return None
)PY";
