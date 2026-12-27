// Script de Ableton Live (Python). @COLA@ se cambia por la carpeta compartida al instalarlo. Al cambiarlo, sube VERSION y ABLETON_VERSION.
static constexpr int ABLETON_VERSION = 2;
static const char* const ABLETON_SCRIPT = R"PY(# Ghost Melodys para Ableton Live: crea las pistas que envia el plugin, con sus notas y sus instrumentos.
# Se activa una vez en Preferencias > Link, Tempo y MIDI > Superficie de control > GhostMelodys.
from __future__ import absolute_import, print_function
import io, json, os, random, time
import Live
from _Framework.ControlSurface import ControlSurface

VERSION = 2
QUEUE = u"@COLA@"
if QUEUE.startswith(u"@"):  # carpeta copiada a mano: busca sola donde escribe el plugin
    QUEUE = os.path.join(os.environ.get("APPDATA") or os.path.expanduser("~/Library"), "DJAMP", "GhostMelodys", "ableton")

KITS = {u"Trap": ["808"], u"Dubstep": ["808"], u"House": ["909"], u"Techno": ["909"], u"A\u00f1os 80": ["707", "linn", "606"],
        u"Lo-fi / R&B": ["78", "lo-fi", "lofi", "vinyl"], u"Ac\u00fastico / jazz": ["acoustic", "jazz", "brush", "session"]}
ROLES = {"bass": ["bass"], "chords": ["pad", "keys", "piano", "chord", "strings"], "lead": ["lead", "pluck", "mallet", "bell"], "answer": ["pluck", "bell", "mallet", "lead"]}


def create_instance(c_instance):
    return GhostMelodys(c_instance)


def plain(text):
    text = text.lower()
    for end in (".vst3", ".vst", ".dll", ".component", ".adg", ".adv"):
        text = text.replace(end, "")
    return "".join(c for c in text if c.isalnum())


class GhostMelodys(ControlSurface):

    def __init__(self, c_instance):
        super(GhostMelodys, self).__init__(c_instance)
        self._gm_ticks = 0
        self._gm_job = None
        self._gm_index = {}
        self.show_message("Ghost Melodys conectado")

    def update_display(self):  # Live la llama cada decima de segundo en su hilo principal
        super(GhostMelodys, self).update_display()
        try:
            self._gm_run()
        except Exception as e:
            self._gm_job = None
            self.log_message("GhostMelodys: %r" % (e,))

    def _gm_run(self):  # un paso por vuelta, para no bloquear Live
        if self._gm_ticks % 30 == 0:
            self._gm_write(u"conectado.txt", {"version": VERSION, "path": os.path.dirname(os.path.abspath(__file__))})
        self._gm_ticks += 1
        if self._gm_job is not None:
            try:
                next(self._gm_job)
            except StopIteration:
                self._gm_job = None
        elif self._gm_ticks % 5 == 0:
            path = os.path.join(QUEUE, u"idea.json")
            if os.path.isfile(path):
                fresh = time.time() - os.path.getmtime(path) < 900
                with io.open(path, encoding="utf-8") as f:
                    job = json.loads(f.read())
                os.remove(path)
                if fresh:  # una idea vieja no aparece por sorpresa
                    self._gm_job = self._gm_make(job)

    def _gm_write(self, name, data):
        if not os.path.isdir(QUEUE):
            os.makedirs(QUEUE)
        path = os.path.join(QUEUE, name)
        with io.open(path + u".tmp", "w", encoding="utf-8") as f:
            f.write(u"%s" % json.dumps(data))
        os.replace(path + u".tmp", path)

    def _gm_make(self, job):
        errors, made, loaded = [], 0, 0
        song = self.song()
        try:
            tempo = max(20.0, min(999.0, float(job["tempo"])))
            if abs(song.tempo - tempo) > 0.01:
                song.tempo = tempo
        except Exception as e:
            errors.append(u"tempo: %s" % e)
        beats, bar = float(job["beats"]), 4.0 * int(job["num"]) / int(job["den"])
        at = 0.0  # detras de lo que ya haya en el Arrangement
        for t in song.tracks:
            try:
                for c in t.arrangement_clips:
                    at = max(at, c.end_time)
            except Exception:
                pass
        at = bar * int((at + bar - 0.001) // bar)
        scene = self._gm_scene(song)
        yield
        for t in job["tracks"]:
            try:
                track = self._gm_track(song, t)
                made += 1
            except Exception as e:
                errors.append(u"%s: %s" % (t["name"], e))
                self.log_message("GhostMelodys %r: %r" % (t["name"], e))
                continue
            yield
            if not t.get("wav"):  # primero el instrumento: el kit dice que pads tiene
                result = [None]
                try:
                    for _ in self._gm_load(song, track, t, result):
                        yield
                except Exception as e:
                    result[0] = u"%s" % e
                if result[0]:
                    errors.append(u"%s: %s" % (t["name"], result[0]))
            try:
                note = self._gm_clip(track, t, beats, scene, at)
                if note:
                    errors.append(u"%s: %s" % (t["name"], note))
            except Exception as e:
                errors.append(u"%s: %s" % (t["name"], e))
                self.log_message("GhostMelodys %r: %r" % (t["name"], e))
            if len(track.devices):
                loaded += 1
        try:
            song.current_song_time = at
            self.application().view.show_view("Arranger")
        except Exception:
            pass
        self._gm_write(u"resultado.json", {"id": job.get("id", ""), "tracks": made, "loaded": loaded, "errors": errors})
        self.show_message("Ghost Melodys: %d pistas creadas" % made)

    def _gm_scene(self, song):  # primera fila libre de la vista Session
        for i in range(len(song.scenes)):
            if not any(i < len(t.clip_slots) and t.clip_slots[i].has_clip for t in song.tracks):
                return i
        song.create_scene(-1)
        return len(song.scenes) - 1

    def _gm_track(self, song, t):
        if t.get("wav"):
            song.create_audio_track(-1)
        else:
            song.create_midi_track(-1)
        track = song.tracks[-1]
        track.name = t["name"]
        try:
            track.color = int(t.get("colour", "#8fd0f7").lstrip("#"), 16)
        except Exception:
            pass
        return track

    def _gm_pad(self, track, pitch):  # si el kit no tiene esa nota, la pieza que mas se parece
        try:
            rack = next(d for d in track.devices if d.can_have_drum_pads)
            pads = dict((p.note, p.name.lower()) for p in rack.drum_pads if len(p.chains))
        except Exception:
            return pitch
        if not pads or pitch in pads:
            return pitch
        names = {70: ("shaker", "marac", "cabasa", "tamb", "hihat", "hat"), 49: ("crash", "cymbal", "ride"), 39: ("clap", "snap", "snare"), 63: ("conga", "bongo", "perc", "tom", "rim"),
                 36: ("kick", "bass drum", "bd"), 38: ("snare", "sd", "rim"), 42: ("closed", "hihat", "hat"), 46: ("open", "hihat", "hat")}.get(pitch, ("perc", "conga", "bongo", "tom", "rim"))
        for word in names:
            for note in sorted(pads):
                if word in pads[note]:
                    return note
        return pitch

    def _gm_clip(self, track, t, beats, scene, at):
        audio = bool(t.get("wav"))
        slot = track.clip_slots[scene]
        if audio:
            if not hasattr(slot, "create_audio_clip"):
                return u"el audio necesita Live 12.0.5"
            slot.create_audio_clip(t["wav"])
        else:
            slot.create_clip(beats)
        clip = slot.clip
        clip.name = t["name"]
        if not audio:
            move = {}
            if t.get("kit") is not None:
                move = dict((p, self._gm_pad(track, p)) for p in set(int(n[0]) for n in t["notes"]))
            clip.add_new_notes(tuple(Live.Clip.MidiNoteSpecification(pitch=move.get(int(n[0]), int(n[0])), start_time=float(n[1]), duration=float(n[2]), velocity=float(n[3])) for n in t["notes"]))
        try:
            track.duplicate_clip_to_arrangement(clip, at)
        except Exception as e:
            return u"solo en la vista Session (%s)" % e
        return None

    def _gm_items(self, root):  # recorre una seccion del navegador por partes; despues queda guardada
        if root in self._gm_index:
            return
        found, stack, seen = [], [(getattr(self.application().browser, root), u"")], 0
        start = time.time()
        while stack and seen < 20000 and time.time() - start < 20:
            tick = time.time()
            while stack and time.time() - tick < 0.04:
                item, path = stack.pop()
                try:
                    for child in item.children:
                        seen += 1
                        name = child.name
                        if child.is_loadable:
                            found.append((name, path, child))
                        if child.is_folder or not child.is_loadable:
                            stack.append((child, path + u"/" + name.lower()))
                except Exception:
                    pass
            yield
        self._gm_index[root] = found

    def _gm_load(self, song, track, t, result):
        item = None
        if t.get("vst"):
            for _ in self._gm_items("plugins"):
                yield
            want = plain(t["vst"])
            same = [x for x in self._gm_index["plugins"] if plain(x[0]) == want] or [x for x in self._gm_index["plugins"] if len(want) > 3 and plain(x[0]).startswith(want)]
            same.sort(key=lambda x: 0 if "vst3" in x[1] else 1)
            if same:
                item = same[0][2]
            else:
                result[0] = u"Live no encuentra %s; puse un sonido suyo parecido" % t["vst"]
        if item is None and t.get("kit") is not None:
            for _ in self._gm_items("drums"):
                yield
            kits = [x for x in self._gm_index["drums"] if "kit" in x[0].lower()]
            for word in KITS.get(t["kit"], ["808", "909"]) + ["core kit", "kit"]:
                pick = [x for x in kits if word in x[0].lower()]
                if pick:
                    item = sorted(pick, key=lambda x: (0 if "core" in x[0].lower() else 1, x[0]))[0][2]
                    break
        elif item is None:
            for _ in self._gm_items("sounds"):
                yield
            item = self._gm_sound(t)
            if item is None:
                for _ in self._gm_items("instruments"):
                    yield
                for name in ("drift", "wavetable", "operator", "analog"):
                    pick = [x for x in self._gm_index["instruments"] if plain(x[0]) == name]
                    if pick:
                        item = pick[0][2]
                        break
        if item is None:
            result[0] = u"no encontre un instrumento en el navegador de Live"
            return
        before = len(track.devices)
        song.view.selected_track = track
        yield
        self.application().browser.load_item(item)
        for _ in range(80):
            if len(track.devices) > before:
                return
            yield
        result[0] = u"%s no termino de cargar" % item.name

    def _gm_sound(self, t):  # el sonido de Live que mas se parece por nombre y carpeta
        words = [w.strip().lower() for w in t.get("words", "").split(",") if w.strip()]
        role = t.get("role", "lead")
        best, top = [], 0
        for name, path, item in self._gm_index["sounds"]:
            low = name.lower()
            if (role == "bass") != ("bass" in path or "bass" in low):
                continue
            score = sum(3 for w in words if w in low) + sum(2 for w in words if w in path) + (1 if any(w in path or w in low for w in ROLES.get(role, [])) else 0)
            if score > top:
                best, top = [], score
            if score == top and score > 0:
                best.append(item)
        return random.choice(best) if best else None
)PY";
