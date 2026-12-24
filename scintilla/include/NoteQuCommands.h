// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "NoteQuPaste.h"
#include "Scintilla.h"

namespace NoteQu {
enum class Action {
    Superscript,
    Subscript,
    SmallCapitals,
    Tracking,
    UnderlineSingle,
    UnderlineDouble,
    UnderlineDotted,
    UnderlineDashed,
    UnderlineWave,
    SingleStrike,
    DoubleStrike,
    AlignLeft,
    AlignCenter,
    AlignRight,
    Justify,
    Left,
    Right,
    First,
    Before,
    After,
    Spacing,
    Bullet,
    DecimalList,
    Outline,
    LowerAlpha,
    UpperAlpha,
    LowerRoman,
    UpperRoman,
    Restart,
    ContinueList,
    Indent,
    Outdent,
    ResetBold,
    ResetItalic,
    ResetUnderline,
    ResetStrike,
    ResetFamily,
    ResetSize,
    ResetFore,
    ResetBack,
    ResetHighlight,
    ResetBaseline,
    ResetTracking,
    ResetSmallCaps,
    ResetAlign,
    ResetLeft,
    ResetRight,
    ResetFirst,
    ResetBefore,
    ResetAfter,
    ResetSpacing,
    ResetList,
    ResetColors,
    ResetFontAndSize,
    ResetParagraph,
    ResetCustom,
    ResetAll,
};
struct Command {
    Action action;
    const char *key, *en, *tr, *es;
    unsigned characters, paragraphs;
};
// Keep labels UTF-8 even when the host project's execution code page is ANSI.
inline const char *commandText(const char8_t *text) { return reinterpret_cast<const char *>(text); }
inline const Command commands[] = {
    {Action::Superscript, "edit.superscript", commandText(u8"Superscript"), commandText(u8"Üst simge"), commandText(u8"Superíndice"), 0, 0},
    {Action::Subscript, "edit.subscript", commandText(u8"Subscript"), commandText(u8"Alt simge"), commandText(u8"Subíndice"), 0, 0},
    {Action::SmallCapitals, "edit.smallCapitals", commandText(u8"Small caps"), commandText(u8"Küçük büyük harfler"), commandText(u8"Versalitas"), 0, 0},
    {Action::Tracking, "edit.tracking", commandText(u8"Character spacing…"), commandText(u8"Karakter aralığı…"), commandText(u8"Espaciado de caracteres…"), 0, 0},
    {Action::UnderlineSingle, "edit.underlineSingle", commandText(u8"Single underline"), commandText(u8"Tek alt çizgi"), commandText(u8"Subrayado sencillo"), 0, 0},
    {Action::UnderlineDouble, "edit.underlineDouble", commandText(u8"Double underline"), commandText(u8"Çift alt çizgi"), commandText(u8"Subrayado doble"), 0, 0},
    {Action::UnderlineDotted, "edit.underlineDotted", commandText(u8"Dotted underline"), commandText(u8"Noktalı alt çizgi"), commandText(u8"Subrayado punteado"), 0, 0},
    {Action::UnderlineDashed, "edit.underlineDashed", commandText(u8"Dashed underline"), commandText(u8"Kesik alt çizgi"), commandText(u8"Subrayado discontinuo"), 0, 0},
    {Action::UnderlineWave, "edit.underlineWave", commandText(u8"Wavy underline"), commandText(u8"Dalgalı alt çizgi"), commandText(u8"Subrayado ondulado"), 0, 0},
    {Action::SingleStrike, "edit.singleStrike", commandText(u8"Strikethrough"), commandText(u8"Üstü çizili"), commandText(u8"Tachado"), 0, 0},
    {Action::DoubleStrike, "edit.doubleStrike", commandText(u8"Double strikethrough"), commandText(u8"Çift üstü çizili"), commandText(u8"Tachado doble"), 0, 0},
    {Action::AlignLeft, "edit.alignLeft", commandText(u8"Align left"), commandText(u8"Sola hizala"), commandText(u8"Alinear a la izquierda"), 0, 0},
    {Action::AlignCenter, "edit.alignCenter", commandText(u8"Center"), commandText(u8"Ortala"), commandText(u8"Centrar"), 0, 0},
    {Action::AlignRight, "edit.alignRight", commandText(u8"Align right"), commandText(u8"Sağa hizala"), commandText(u8"Alinear a la derecha"), 0, 0},
    {Action::Justify, "edit.justify", commandText(u8"Justify"), commandText(u8"İki yana yasla"), commandText(u8"Justificar"), 0, 0},
    {Action::Left, "edit.left", commandText(u8"Left indent…"), commandText(u8"Sol girinti…"), commandText(u8"Sangría izquierda…"), 0, 0},
    {Action::Right, "edit.right", commandText(u8"Right indent…"), commandText(u8"Sağ girinti…"), commandText(u8"Sangría derecha…"), 0, 0},
    {Action::First, "edit.first", commandText(u8"First line or hanging indent…"), commandText(u8"İlk satır veya asılı girinti…"), commandText(u8"Primera línea o francesa…"), 0, 0},
    {Action::Before, "edit.before", commandText(u8"Space before…"), commandText(u8"Önceki boşluk…"), commandText(u8"Espacio anterior…"), 0, 0},
    {Action::After, "edit.after", commandText(u8"Space after…"), commandText(u8"Sonraki boşluk…"), commandText(u8"Espacio posterior…"), 0, 0},
    {Action::Spacing, "edit.spacing", commandText(u8"Line spacing…"), commandText(u8"Satır aralığı…"), commandText(u8"Interlineado…"), 0, 0},
    {Action::Bullet, "edit.bullet", commandText(u8"Bullets"), commandText(u8"Madde işaretleri"), commandText(u8"Viñetas"), 0, 0},
    {Action::DecimalList, "edit.decimalList", commandText(u8"Numbering"), commandText(u8"Numaralandırma"), commandText(u8"Numeración"), 0, 0},
    {Action::Outline, "edit.outline", commandText(u8"Multilevel numbering"), commandText(u8"Çok düzeyli numaralandırma"), commandText(u8"Lista multinivel"), 0, 0},
    {Action::LowerAlpha, "edit.lowerAlpha", commandText(u8"Lowercase letters"), commandText(u8"Küçük harfler"), commandText(u8"Letras minúsculas"), 0, 0},
    {Action::UpperAlpha, "edit.upperAlpha", commandText(u8"Uppercase letters"), commandText(u8"Büyük harfler"), commandText(u8"Letras mayúsculas"), 0, 0},
    {Action::LowerRoman, "edit.lowerRoman", commandText(u8"Lowercase Roman numerals"), commandText(u8"Küçük Romen rakamları"), commandText(u8"Números romanos en minúsculas"), 0, 0},
    {Action::UpperRoman, "edit.upperRoman", commandText(u8"Uppercase Roman numerals"), commandText(u8"Büyük Romen rakamları"), commandText(u8"Números romanos en mayúsculas"), 0, 0},
    {Action::Restart, "edit.restart", commandText(u8"Restart numbering at…"), commandText(u8"Numarayı yeniden başlat…"), commandText(u8"Reiniciar numeración en…"), 0, 0},
    {Action::ContinueList, "edit.continueList", commandText(u8"Continue numbering"), commandText(u8"Numaralandırmaya devam et"), commandText(u8"Continuar numeración"), 0, 0},
    {Action::Indent, "edit.indent", commandText(u8"Increase list level"), commandText(u8"Liste düzeyini artır"), commandText(u8"Aumentar nivel de lista"), 0, 0},
    {Action::Outdent, "edit.outdent", commandText(u8"Decrease list level"), commandText(u8"Liste düzeyini azalt"), commandText(u8"Disminuir nivel de lista"), 0, 0},
    {Action::ResetBold, "reset.bold", commandText(u8"Bold"), commandText(u8"Kalın"), commandText(u8"Negrita"), Bold, 0},
    {Action::ResetItalic, "reset.italic", commandText(u8"Italic"), commandText(u8"İtalik"), commandText(u8"Cursiva"), Italic, 0},
    {Action::ResetUnderline, "reset.underline", commandText(u8"Underline"), commandText(u8"Alt çizgi"), commandText(u8"Subrayado"), Underline, 0},
    {Action::ResetStrike, "reset.strike", commandText(u8"Strikethrough"), commandText(u8"Üst çizgi"), commandText(u8"Tachado"), Strike, 0},
    {Action::ResetFamily, "reset.family", commandText(u8"Font"), commandText(u8"Yazı tipi"), commandText(u8"Fuente"), Family, 0},
    {Action::ResetSize, "reset.size", commandText(u8"Font size"), commandText(u8"Yazı boyutu"), commandText(u8"Tamaño"), Size, 0},
    {Action::ResetFore, "reset.fore", commandText(u8"Text color"), commandText(u8"Metin rengi"), commandText(u8"Color de texto"), Fore, 0},
    {Action::ResetBack, "reset.back", commandText(u8"Background color"), commandText(u8"Arka plan rengi"), commandText(u8"Color de fondo"), Back, 0},
    {Action::ResetHighlight, "reset.highlight", commandText(u8"Highlight"), commandText(u8"Vurgu rengi"), commandText(u8"Resaltado"), Highlight, 0},
    {Action::ResetBaseline, "reset.baseline", commandText(u8"Superscript and subscript"), commandText(u8"Üst ve alt simge"), commandText(u8"Superíndice y subíndice"), Baseline, 0},
    {Action::ResetTracking, "reset.tracking", commandText(u8"Character spacing"), commandText(u8"Karakter aralığı"), commandText(u8"Espaciado de caracteres"), Tracking, 0},
    {Action::ResetSmallCaps, "reset.smallCaps", commandText(u8"Small caps"), commandText(u8"Küçük büyük harfler"), commandText(u8"Versalitas"), SmallCaps, 0},
    {Action::ResetAlign, "reset.align", commandText(u8"Alignment"), commandText(u8"Hizalama"), commandText(u8"Alineación"), 0, Align},
    {Action::ResetLeft, "reset.left", commandText(u8"Left indent"), commandText(u8"Sol girinti"), commandText(u8"Sangría izquierda"), 0, LeftIndent},
    {Action::ResetRight, "reset.right", commandText(u8"Right indent"), commandText(u8"Sağ girinti"), commandText(u8"Sangría derecha"), 0, RightIndent},
    {Action::ResetFirst, "reset.first", commandText(u8"First line or hanging indent"), commandText(u8"İlk satır veya asılı girinti"), commandText(u8"Primera línea o francesa"), 0, FirstIndent},
    {Action::ResetBefore, "reset.before", commandText(u8"Space before"), commandText(u8"Önceki boşluk"), commandText(u8"Espacio anterior"), 0, SpaceBefore},
    {Action::ResetAfter, "reset.after", commandText(u8"Space after"), commandText(u8"Sonraki boşluk"), commandText(u8"Espacio posterior"), 0, SpaceAfter},
    {Action::ResetSpacing, "reset.spacing", commandText(u8"Line spacing"), commandText(u8"Satır aralığı"), commandText(u8"Interlineado"), 0, LineSpacing},
    {Action::ResetList, "reset.list", commandText(u8"List structure"), commandText(u8"Liste yapısı"), commandText(u8"Estructura de lista"), 0, List},
    {Action::ResetColors, "reset.colors", commandText(u8"All colors"), commandText(u8"Tüm renkler"), commandText(u8"Todos los colores"), Fore + Back + Highlight, 0},
    {Action::ResetFontAndSize, "reset.fontAndSize", commandText(u8"Font and size"), commandText(u8"Yazı tipi ve boyutu"), commandText(u8"Fuente y tamaño"), Family + Size, 0},
    {Action::ResetParagraph, "reset.paragraph", commandText(u8"Paragraph formatting"), commandText(u8"Paragraf biçimi"), commandText(u8"Formato de párrafo"), 0, ParagraphFields},
    {Action::ResetCustom, "reset.custom", commandText(u8"Custom reset…"), commandText(u8"Özel sıfırlama…"), commandText(u8"Restablecimiento personalizado…"), 0, 0},
    {Action::ResetAll, "reset.all", commandText(u8"Clear all formatting"), commandText(u8"Tüm biçimlendirmeyi temizle"), commandText(u8"Borrar todo el formato"), All, BlockFields},
};
constexpr bool takesNumber(Action action) {
    return action == Action::Tracking || action == Action::Restart ||
           (action >= Action::Left && action <= Action::Spacing);
}

template <class Send>
bool execute(Send send, Action action, int value = 0, Fields fields = {}) {
    if (send(SCI_GETREADONLY,0,0) || static_cast<size_t>(action) >= std::size(commands)) return false;
    const auto ptr=[](auto &arg) { return reinterpret_cast<intptr_t>(&arg); };
    const auto &cmd = commands[static_cast<size_t>(action)];
    const auto count = send(SCI_GETSELECTIONS,0,0);
    bool changed = false;
    send(SCI_BEGINUNDOACTION,0,0);
    for (intptr_t index=0; index<count; ++index) {
        const auto start=send(SCI_GETSELECTIONNSTART,index,0);
        const auto end=send(SCI_GETSELECTIONNEND,index,0);
        Change c{start,end,{},cmd.characters};
        BlockChange b{start,end,{},cmd.paragraphs};
        auto &f=c.value;
        auto &p=b.value;
        if (action == Action::ResetCustom) {
            c.fields=fields.characters;
            b.fields=fields.paragraphs;
        } else if (action <= Action::DoubleStrike) {
            SelectionFormat original{start,end,{},0};
            send(GetFormat,0,ptr(original));
            switch(action) {
            case Action::Subscript:
            case Action::Superscript:
                f.mask=Baseline;
                f.baseline=action==Action::Subscript ? -1 : 1;
                if (original.value.baseline==f.baseline && !(original.mixed & Baseline)) f.mask=0;
                break;
            case Action::SmallCapitals:
                f.mask=SmallCaps; f.smallCaps=!original.value.smallCaps || (original.mixed&SmallCaps); break;
            case Action::Tracking:
                f.mask=Tracking; f.tracking=value; break;
            case Action::SingleStrike:
            case Action::DoubleStrike:
                f.mask=Strike; f.strike=true; f.doubleStrike=action==Action::DoubleStrike; break;
            default:
                f.mask=Underline; f.underline=true;
                f.underlineStyle=static_cast<int>(action)-static_cast<int>(Action::UnderlineSingle);
                break;
            }
            c.fields=action<=Action::Subscript ? static_cast<unsigned>(Baseline) : f.mask;
        } else if (action <= Action::Spacing) {
            switch(action) {
            case Action::Left: b.fields=LeftIndent; p.left=value; break;
            case Action::Right: b.fields=RightIndent; p.right=value; break;
            case Action::First: b.fields=FirstIndent; p.first=value; break;
            case Action::Before: b.fields=SpaceBefore; p.before=value; break;
            case Action::After: b.fields=SpaceAfter; p.after=value; break;
            case Action::Spacing: b.fields=LineSpacing; p.lineSpacing=value; break;
            default: b.fields=Align; p.align=static_cast<int>(action)-static_cast<int>(Action::AlignLeft); break;
            }
        } else if (action <= Action::Outdent) {
            send(GetBlock,start,ptr(p));
            if (action == Action::Indent || action == Action::Outdent) {
                b.levelDelta=action==Action::Indent ? 1 : -1;
            } else {
                State state;
                send(GetState,0,ptr(state));
                const auto line=send(SCI_POSITIONFROMLINE,send(SCI_LINEFROMPOSITION,start,0),0);
                auto prev=state.blocks.lower_bound(line);
                while (prev!=state.blocks.begin()) { --prev; if (prev->second.kind) break; }
                const bool hasPrevious=prev!=state.blocks.end() && prev->first<line && prev->second.kind;
                b.fields=List;
                if (action==Action::ContinueList) {
                    if (!hasPrevious) continue;
                    p=prev->second;
                    p.restart=false;
                } else if (action==Action::Restart && p.kind) {
                    p.restart=true;
                    p.start=value;
                } else {
                    const int kind=action==Action::Restart ? 2 :
                        static_cast<int>(action)-static_cast<int>(Action::Bullet)+1;
                    if (p.kind==kind) p={};
                    else {
                        p.kind=kind;
                        if (!p.listId) {
                            int next=1;
                            for (const auto &entry : state.blocks)
                                if (entry.second.listId>=next && entry.second.listId<INT32_MAX)
                                    next=entry.second.listId+1;
                            p.listId=next;
                        }
                        p.restart=action==Action::Restart;
                        p.start=p.restart ? value : 1;
                    }
                }
            }
        }
        if (c.fields) changed |= send(ApplyFormat,0,ptr(c))!=0;
        if (b.fields || b.levelDelta) changed |= send(ApplyBlock,0,ptr(b))!=0;
    }
    send(SCI_ENDUNDOACTION,0,0);
    return changed;
}
} // namespace NoteQu
