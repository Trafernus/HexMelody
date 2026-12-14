// Captura: detecta tonalidad y acordes de lo que se toca y arma el arreglo
struct Analysis
{
    int key = 0, bars = 4;
    bool minor = false;
    std::vector<Note> melody;
};

inline bool analyze (std::vector<Note> take, double barLen, bool hostAligned, Analysis& a)
{
    if (take.size() < 3) return false;
    std::sort (take.begin(), take.end(), [] (const Note& x, const Note& y) { return x.start < y.start || (x.start == y.start && x.pitch > y.pitch); });
    const double first = take.front().start, base = hostAligned ? std::floor ((first + 0.1) / barLen) * barLen : first;
    double weight[12] {}, end = 0;
    a.melody.clear();
    for (auto n : take)
    {
        n.start = juce::jmax (0.0, std::round ((n.start - base) * 4) / 4);
        n.length = juce::jmax (0.25, std::round (n.length * 4) / 4);
        if (n.start >= 8 * barLen) break; // máximo 8 compases
        if (! a.melody.empty())
        {
            auto& p = a.melody.back();
            if (std::abs (n.start - p.start) < 0.01) continue; // melodía = nota más aguda
            p.length = juce::jmin (p.length, n.start - p.start);
        }
        a.melody.push_back (n);
    }
    for (auto& n : a.melody) { weight[n.pitch % 12] += n.length; end = juce::jmax (end, n.start + n.length); }
    a.bars = end > 4 * barLen + 0.01 ? 8 : 4;

    // perfiles de Krumhansl-Kessler
    static const double PROFILE[2][12] = { {6.35,2.23,3.48,2.33,4.38,4.09,2.52,5.19,2.39,3.66,2.29,2.88},
                                           {6.33,2.68,3.52,5.38,2.60,3.53,2.54,4.75,3.98,2.69,3.34,3.17} };
    double best = -2;
    double mean = 0;
    for (double w : weight) mean += w / 12;
    for (int m = 0; m < 2; ++m)
        for (int k = 0; k < 12; ++k)
        {
            double avg = 0, top = 0, x = 0, y = 0;
            for (double v : PROFILE[m]) avg += v / 12;
            for (int i = 0; i < 12; ++i)
            {
                const double p = PROFILE[m][i] - avg, w = weight[(k + i) % 12] - mean;
                top += p * w; x += p * p; y += w * w;
            }
            const double r = top / std::sqrt (x * y + 1e-9);
            if (r > best) { best = r; a.key = k; a.minor = m == 1; }
        }
    return ! a.melody.empty();
}

// un acorde por compás; variante 0 = más fiel, 1 = alternativa, 2 = más emotiva
inline std::vector<int> harmonize (const Analysis& a, double barLen, int variant)
{
    const auto& scale = SCALES[a.minor ? 5u : 0u].steps;
    std::vector<int> result;
    for (int bar = 0; bar < a.bars; ++bar)
    {
        std::vector<std::pair<double, int>> options;
        for (int d = 0; d < 7; ++d)
        {
            if (d == (a.minor ? 1 : 6)) continue; // sin disminuidos
            double score = d == 0 && (bar == 0 || bar == a.bars - 1) ? 1.5 : (d == 3 || d == 4 || d == 5) ? 0.3 : 0.0;
            if (variant == 2 && (d == 5 || d == 3)) score += 1.0;
            if (! result.empty() && result.back() == d) score -= 0.6;
            for (auto& n : a.melody)
            {
                if (n.start < bar * barLen || n.start >= (bar + 1) * barLen) continue;
                const int pc = (n.pitch - a.key + 120) % 12;
                for (int t = 0; t < 3; ++t)
                    if (degreePitch (scale, d + 2 * t) % 12 == pc)
                        score += n.length * (std::fmod (n.start, 1.0) < 0.01 ? 2.0 : 1.0);
            }
            options.push_back ({ score, d });
        }
        std::stable_sort (options.begin(), options.end(), [] (auto& x, auto& y) { return x.first > y.first; });
        result.push_back (options[variant == 1 ? 1u : 0u].second);
    }
    return result;
}

struct Ideas { int harmony = 0, bass = 0; bool inScale = false, answer = false; int octave = 0; };

inline std::vector<Note> buildCapture (const Analysis& a, const Settings& s, double barLen, const Ideas& idea)
{
    const auto& scale = SCALES[a.minor ? 5u : 0u].steps;
    const auto chords = harmonize (a, barLen, idea.harmony);
    auto inKey = [&] (int pitch) {
        for (int st : scale) if ((a.key + st) % 12 == pitch % 12) return true;
        return false;
    };
    std::vector<Note> out;
    const double half = a.bars * barLen / 2;
    for (auto n : a.melody)
    {
        if (idea.answer && n.start >= half) continue;
        n.channel = 1;
        if (idea.inScale && ! inKey (n.pitch)) n.pitch += inKey (n.pitch - 1) ? -1 : 1;
        n.pitch = juce::jlimit (24, 108, n.pitch + 12 * idea.octave);
        out.push_back (n);
    }
    if (idea.answer) // la segunda mitad repite la frase y resuelve en la tónica
    {
        const size_t count = out.size();
        for (size_t i = 0; i < count; ++i) { auto n = out[i]; n.start += half; out.push_back (n); }
        if (count > 0) { auto& last = out.back(); last.pitch += ((a.key - last.pitch % 12 + 18) % 12) - 6; }
    }
    static const char* const BASS[] = { "", "x-------x---x---", "x..x..x.x..x..x.", "..x...x...x...x." };
    const juce::String bp (idea.bass == 0 ? GENRES[(size_t) s.genre].bass : BASS[idea.bass]);
    const int steps = juce::roundToInt (barLen * 4);
    for (int bar = 0; bar < a.bars; ++bar)
    {
        const int d = chords[(size_t) bar];
        for (int t = 0; t < 3; ++t)
        {
            int p = (a.key + degreePitch (scale, d + 2 * t)) % 12 + 48;
            if (p < 52) p += 12;
            out.push_back ({ 2, p, 66, bar * barLen, barLen * 0.98 });
        }
        for (int i = 0; i < steps; ++i)
        {
            if (bp[i % bp.length()] != 'x') continue;
            int len = 1;
            while (i + len < steps && len < 6 && bp[(i + len) % bp.length()] != 'x') ++len;
            out.push_back ({ 3, 36 + (a.key + degreePitch (scale, d)) % 12, 100, bar * barLen + i * 0.25, len * 0.23 });
        }
    }
    return out;
}
