// O ícone do volume, do pacote: mudo, sem som ou uma a três ondas (mod: VolumeGlyph,
// linha 104341, com kGlyphMute e os quatro kGlyphVolume).
import QtQuick

Icone {
    // -1 mudo, 0 sem som, 1 a 3 ondas (SoundModel.level).
    property int nivel: 3

    nome: ["mute", "volume-0", "volume-1", "volume-2", "volume"][Math.max(-1, Math.min(3, nivel)) + 1]
}
