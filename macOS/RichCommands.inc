// Copyright (C) 2026 Berk Kivircik.
// SPDX-License-Identifier: GPL-3.0-only

static NSString *NXRichName(const NoteQu::Command &command) {
    return NXStorageLabel(@(command.en),@(command.tr),@(command.es));
}

static NSString *NXPasteTitle(NSInteger mode) {
    switch(mode) {
    case 0: return NXStorageLabel(@"Keep Source Formatting",@"Kaynak biçimlendirmesini koru",@"Mantener formato de origen");
    case 1: return NXStorageLabel(@"Match Destination",@"Hedef biçimlendirmesini kullan",@"Usar formato de destino");
    case 2: return NXStorageLabel(@"Text Only",@"Yalnızca metin",@"Solo texto");
    case 3: return NXStorageLabel(@"Paste Without Colors",@"Renkler olmadan yapıştır",@"Pegar sin colores");
    default: return NXStorageLabel(@"Paste Special…",@"Özel yapıştır…",@"Pegado especial…");
    }
}

static NoteQu::PastePolicy NXPastePolicy(NSDictionary *settings) {
    NoteQu::PastePolicy policy;
    NSInteger mode=[settings[@"pasteMode"] integerValue];
    if (mode>=0 && mode<=4) policy.mode=static_cast<NoteQu::PasteMode>(mode);
    if ([settings[@"rememberPasteFields"] boolValue]) {
        if (settings[@"pasteCharacters"]) policy.customFields.characters=[settings[@"pasteCharacters"] unsignedIntValue]&NoteQu::All;
        if (settings[@"pasteBlocks"]) policy.customFields.paragraphs=[settings[@"pasteBlocks"] unsignedIntValue]&NoteQu::BlockFields;
        if (settings[@"pasteLinks"]) policy.customFields.links=[settings[@"pasteLinks"] boolValue];
    }
    return policy;
}

static void NXDialogButtons(NSAlert *alert) {
    [alert addButtonWithTitle:NXStorageLabel(@"Apply",@"Uygula",@"Aplicar")];
    [alert addButtonWithTitle:NXStorageLabel(@"Cancel",@"İptal",@"Cancelar")].keyEquivalent=@"\e";
}

// Field tags are shared actions. Iterate the single-field resets only,
// leaving compound presets out of the checklist.
static BOOL NXChooseFields(NoteQu::Fields &fields, BOOL paste) {
    NSAlert *alert=[NSAlert new];
    alert.messageText=paste ? NXStorageLabel(@"Keep these properties",@"Bu özellikleri koru",@"Conservar estas propiedades") :
        NXStorageLabel(@"Reset these properties",@"Bu özellikleri sıfırla",@"Restablecer estas propiedades");
    NSView *content=[[NSView alloc]initWithFrame:NSMakeRect(0,0,530,298)];
    NSMutableArray<NSButton *> *controls=[NSMutableArray new];
    for (const auto &command : NoteQu::commands) {
        if (command.action<NoteQu::Action::ResetBold || command.action>NoteQu::Action::ResetList) continue;
        NSButton *box=[NSButton checkboxWithTitle:NXRichName(command) target:nil action:nil];
        box.tag=static_cast<NSInteger>(command.action);
        box.state=((fields.characters&command.characters)||(fields.paragraphs&command.paragraphs)) ?
            NSControlStateValueOn : NSControlStateValueOff;
        [controls addObject:box];
    }
    if (paste) {
        NSButton *links=[NSButton checkboxWithTitle:NXStorageLabel(@"Hyperlinks",@"Köprüler",@"Hipervínculos") target:nil action:nil];
        links.tag=-1;
        links.state=fields.links ? NSControlStateValueOn : NSControlStateValueOff;
        [controls addObject:links];
    }
    NSInteger index=0;
    for (NSButton *control in controls) {
        control.frame=NSMakeRect(265*(index/11),270-(index%11)*26,264,24);
        control.toolTip=control.title;
        [content addSubview:control];
        ++index;
    }
    alert.accessoryView=content;
    NXDialogButtons(alert);
    if ([alert runModal]!=NSAlertFirstButtonReturn) return NO;
    fields={0,0,false};
    for (NSButton *control in controls) {
        if (control.state!=NSControlStateValueOn) continue;
        if (control.tag==-1) fields.links=true;
        else {
            const auto &command=NoteQu::commands[control.tag];
            fields.characters|=command.characters;
            fields.paragraphs|=command.paragraphs;
        }
    }
    return YES;
}

static BOOL NXChooseNumber(NoteQu::Action action, ScintillaView *view, int &result) {
    using A=NoteQu::Action;
    const auto at=Send(view,SCI_GETSELECTIONSTART);
    NoteQu::ParagraphStyle block;
    Send(view,NoteQu::GetBlock,at,reinterpret_cast<sptr_t>(&block));
    NoteQu::SelectionFormat query{at,Send(view,SCI_GETSELECTIONEND)};
    Send(view,NoteQu::GetFormat,0,reinterpret_cast<sptr_t>(&query));
    int low=0, high=144000, scale=100, value=0;
    NSString *unit=@"pt";
    switch(action) {
    case A::Tracking: low=-9600; high=9600; value=query.value.tracking; break;
    case A::Left: value=block.left; break;
    case A::Right: value=block.right; break;
    case A::First: low=-144000; value=block.first; break;
    case A::Before: value=block.before; break;
    case A::After: value=block.after; break;
    case A::Spacing: low=25; high=1000; value=block.lineSpacing; scale=1; unit=@"%"; break;
    case A::Restart: low=1; high=1000000; value=block.start; scale=1; unit=@""; break;
    default: return NO;
    }
    NSAlert *alert=[NSAlert new];
    alert.messageText=NXRichName(NoteQu::commands[static_cast<size_t>(action)]);
    NSNumberFormatter *formatter=[NSNumberFormatter new];
    formatter.numberStyle=NSNumberFormatterDecimalStyle;
    formatter.usesGroupingSeparator=NO;
    formatter.maximumFractionDigits=scale==1 ? 0 : 2;
    alert.informativeText=[NSString stringWithFormat:@"%@ – %@ %@",
        [formatter stringFromNumber:@(static_cast<double>(low)/scale)],
        [formatter stringFromNumber:@(static_cast<double>(high)/scale)],unit];
    NSTextField *field=[[NSTextField alloc]initWithFrame:NSMakeRect(0,0,230,26)];
    field.stringValue=[formatter stringFromNumber:@(static_cast<double>(value)/scale)];
    [field setAccessibilityLabel:alert.messageText];
    alert.accessoryView=field;
    NXDialogButtons(alert);
    alert.window.initialFirstResponder=field;
    while ([alert runModal]==NSAlertFirstButtonReturn) {
        NSNumber *n=[formatter numberFromString:field.stringValue];
        const double scaled=n.doubleValue*scale;
        if (n && std::isfinite(scaled) && scaled>=low && scaled<=high &&
            (scale!=1 || std::round(scaled)==scaled)) {
            result=static_cast<int>(std::lround(scaled));
            return YES;
        }
        NSBeep();
        [field selectText:nil];
    }
    return NO;
}

static NSMenu *NXRichGroup(NSMenu *parent, NSString *name, NSString *identifier) {
    NSMenuItem *item=[[NSMenuItem alloc]initWithTitle:name action:nil keyEquivalent:@""];
    item.identifier=[@"notequ." stringByAppendingString:identifier];
    item.submenu=[[NSMenu alloc]initWithTitle:name];
    [parent addItem:item];
    return item.submenu;
}

static void NXAddAction(NSMenu *menu, NSString *title, NXApp *app, SEL selector,
                        NSInteger tag, NSString *identifier) {
    NSMenuItem *item=[[NSMenuItem alloc]initWithTitle:title action:selector keyEquivalent:@""];
    item.tag=tag;
    item.target=app;
    item.identifier=[@"notequ." stringByAppendingString:identifier];
    [menu addItem:item];
}

static void NXAddModes(NSMenu *menu, NXApp *app, SEL selector) {
    NSArray *identifiers=@[@"paste.source",@"paste.destination",@"paste.text",@"paste.noColors",@"paste.special"];
    for (NSInteger i=0;i<5;++i)
        NXAddAction(menu,NXPasteTitle(i),app,selector,i,identifiers[i]);
}

static NSString *NXOptionsTitle() {
    return NXStorageLabel(@"Paste Options",@"Yapıştırma seçenekleri",@"Opciones de pegado");
}

static NSString *NXResetTitle() {
    return NXStorageLabel(@"Reset Formatting",@"Biçimlendirmeyi sıfırla",@"Restablecer formato");
}

@implementation NXApp (RichCommands)
- (void)buildRichMenus {
    NSMenu *format=[NSApp.mainMenu itemWithTitle:@"Format"].submenu;
    self.richToolbarMenu=[NSMenu new];
    for (NSMenu *menu in @[format,self.richToolbarMenu]) {
        using A=NoteQu::Action;
        NXAddAction(menu,NXStorageLabel(@"Add or Edit Link…",@"Bağlantı ekle veya düzenle…",@"Añadir o editar enlace…"),
                    self,@selector(editEmbeddedLink:),0,@"link.edit");
        NXAddAction(menu,NXStorageLabel(@"Remove Link",@"Bağlantıyı kaldır",@"Quitar enlace"),
                    self,@selector(editEmbeddedLink:),1,@"link.remove");
        NSMenu *characters=NXRichGroup(menu,NXStorageLabel(@"Character",@"Karakter",@"Carácter"),@"character");
        NSMenu *paragraphs=NXRichGroup(menu,NXStorageLabel(@"Paragraph",@"Paragraf",@"Párrafo"),@"paragraph");
        NSMenu *lists=NXRichGroup(menu,NXStorageLabel(@"Lists",@"Listeler",@"Listas"),@"lists");
        NSMenu *resets=NXRichGroup(menu,NXResetTitle(),@"reset");
        for (const auto &command : NoteQu::commands) {
            NSMenu *group=command.action<=A::DoubleStrike ? characters : command.action<=A::Spacing ? paragraphs :
                command.action<=A::Outdent ? lists : resets;
            NXAddAction(group,NXRichName(command),self,@selector(richCommand:),
                static_cast<NSInteger>(command.action),@(command.key));
        }
    }
    NSMenu *colors=NXRichGroup(self.richToolbarMenu,NXStorageLabel(@"Colors",@"Renkler",@"Colores"),@"colors");
    for (const auto action : {NoteQu::Action::ResetFore,NoteQu::Action::ResetBack,NoteQu::Action::ResetHighlight}) {
        const auto &command=NoteQu::commands[static_cast<size_t>(action)];
        NSString *title=NXRichName(command);
        [self item:colors title:[title stringByAppendingString:@"…"] action:@selector(pickColor:) key:@"" tag:command.characters];
        NSString *automatic=action==NoteQu::Action::ResetFore ? NXStorageLabel(@"Automatic",@"Otomatik",@"Automático") :
            NXStorageLabel(@"No color",@"Renk yok",@"Sin color");
        [self item:colors title:[NSString stringWithFormat:@"%@ — %@",title,automatic] action:@selector(richCommand:) key:@"" tag:static_cast<NSInteger>(action)];
    }
    NSMenu *edit=[NSApp.mainMenu itemWithTitle:@"Edit"].submenu;
    NXAddModes(NXRichGroup(edit,NXStorageLabel(@"Paste As",@"Farklı yapıştır",@"Pegar como"),@"paste"),self,@selector(pasteMode:));
    NXAddAction(edit,NXOptionsTitle(),self,@selector(showPasteOptions:),0,@"paste.options");
    NSMenu *settings=NXRichGroup([NSApp.mainMenu itemAtIndex:0].submenu,
        NXStorageLabel(@"Settings",@"Ayarlar",@"Configuración"),@"settings");
    NXAddAction(settings,NXStorageLabel(@"Paste…",@"Yapıştır…",@"Pegar…"),self,@selector(pastePreferences:),0,@"settings.paste");
}

- (void)showRichMenu:(NSButton *)sender {
    [self.richToolbarMenu popUpMenuPositioningItem:nil atLocation:NSMakePoint(0,NSMinY(sender.bounds)) inView:sender];
}

- (void)editEmbeddedLink:(id)sender {
    ScintillaView *view=self.current.editor;
    if (!view || Send(view,SCI_GETREADONLY) || Send(view,SCI_GETSELECTIONS)!=1 ||
        Send(view,SCI_GETSELECTIONMODE)!=SC_SEL_STREAM) return;
    const auto start=Send(view,SCI_GETSELECTIONSTART), end=Send(view,SCI_GETSELECTIONEND);
    NoteQu::Link link;
    const bool found=Send(view,start==end ? NoteQu::GetLink : NoteQu::GetNextLink,start,
                          reinterpret_cast<sptr_t>(&link)) && (start==end || link.start<end);
    if ((!found && start==end) || (found && (link.start>start || link.end<end))) {
        Alert(NXStorageLabel(@"Select unlinked text or place the caret inside one link.",
            @"Bağlantısız metin seçin veya imleci bir bağlantının içine yerleştirin.",
            @"Selecciona texto sin enlaces o coloca el cursor dentro de un enlace."));
        return;
    }
    if (!found) link={start,end,{}};
    if ([sender tag]) {
        if (!found) return;
        link.target.clear();
    } else {
        NSAlert *dialog=[NSAlert new];
        dialog.messageText=NXStorageLabel(@"Link Address",@"Bağlantı adresi",@"Dirección del enlace");
        dialog.informativeText=NXStorageLabel(@"Enter a full HTTP or HTTPS address.",
            @"Tam bir HTTP veya HTTPS adresi girin.",@"Introduce una dirección HTTP o HTTPS completa.");
        NSTextField *field=[[NSTextField alloc]initWithFrame:NSMakeRect(0,0,380,26)];
        field.stringValue=@(link.target.c_str());
        field.placeholderString=@"https://";
        [field setAccessibilityLabel:dialog.messageText];
        dialog.accessoryView=field;
        NXDialogButtons(dialog);
        dialog.window.initialFirstResponder=field;
        for (;;) {
            if ([dialog runModal]!=NSAlertFirstButtonReturn) return;
            if (NXWebURL(field.stringValue)) break;
            NSBeep();
            [field selectText:nil];
        }
        link.target=field.stringValue.UTF8String;
    }
    if (view!=self.current.editor || Send(view,SCI_GETREADONLY) ||
        start!=Send(view,SCI_GETSELECTIONSTART) || end!=Send(view,SCI_GETSELECTIONEND)) return;
    Send(view,NoteQu::ApplyLink,0,reinterpret_cast<sptr_t>(&link));
    [self tick:nil];
}

- (void)richCommand:(id)sender {
    [self applyRichAction:static_cast<NoteQu::Action>([sender tag])];
}

- (void)applyRichAction:(NoteQu::Action)action {
    ScintillaView *view=self.current.editor;
    if (!view || Send(view,SCI_GETREADONLY) || static_cast<size_t>(action)>=std::size(NoteQu::commands)) return;
    int value=0;
    NoteQu::Fields fields{0,0,false};
    if (NoteQu::takesNumber(action) && !NXChooseNumber(action,view,value)) return;
    if (action==NoteQu::Action::ResetCustom && !NXChooseFields(fields,NO)) return;
    if (view!=self.current.editor) return;
    NoteQu::execute([&](unsigned message,uptr_t w,sptr_t l){return Send(view,message,w,l);},action,value,fields);
    [self.window makeFirstResponder:view.content];
    [self tick:nil];
}

- (BOOL)validateRichCommand:(NSMenuItem *)item {
    ScintillaView *view=self.current.editor;
    if (!view || Send(view,SCI_GETREADONLY)) return NO;
    if (item.action==@selector(showPasteOptions:)) return Send(view,NoteQu::GetLastPaste)!=0;
    if (item.action==@selector(pasteMode:)) return Send(view,SCI_CANPASTE)!=0;
    NoteQu::SelectionFormat q{Send(view,SCI_GETSELECTIONSTART),Send(view,SCI_GETSELECTIONEND)};
    Send(view,NoteQu::GetFormat,0,reinterpret_cast<sptr_t>(&q));
    unsigned field=0;
    bool checked=false;
    if (item.action==@selector(toggleFormat:)) {
        field=static_cast<unsigned>(item.tag);
        checked=field==NoteQu::Bold ? q.value.bold : field==NoteQu::Italic ? q.value.italic :
            field==NoteQu::Underline ? q.value.underline : q.value.strike;
    } else {
        using A=NoteQu::Action;
        const auto action=item.action==@selector(makeList:) ? (item.tag ? A::DecimalList : A::Bullet) :
            static_cast<A>(item.tag);
        if (action==A::Superscript || action==A::Subscript) {
            field=NoteQu::Baseline;
            checked=q.value.baseline==(action==A::Subscript ? -1 : 1);
        } else if (action==A::SmallCapitals) {
            field=NoteQu::SmallCaps;
            checked=q.value.smallCaps;
        } else if (action>=A::UnderlineSingle && action<=A::UnderlineWave) {
            field=NoteQu::Underline;
            checked=q.value.underline && q.value.underlineStyle==static_cast<int>(action)-static_cast<int>(A::UnderlineSingle);
        } else if (action==A::SingleStrike || action==A::DoubleStrike) {
            field=NoteQu::Strike;
            checked=q.value.strike && q.value.doubleStrike==(action==A::DoubleStrike);
        } else if (action>=A::AlignLeft && action<=A::Outdent) {
            NoteQu::ParagraphStyle p;
            Send(view,NoteQu::GetBlock,q.start,reinterpret_cast<sptr_t>(&p));
            if (action<=A::Justify) checked=p.align==static_cast<int>(action)-static_cast<int>(A::AlignLeft);
            if (action>=A::Bullet && action<=A::UpperRoman)
                checked=p.kind==1+static_cast<int>(action)-static_cast<int>(A::Bullet);
            if (action==A::Outdent) return p.kind && p.level>0;
            if (action==A::Indent) return p.kind && p.level<8;
        }
    }
    item.state=(q.mixed&field) ? NSControlStateValueMixed : checked ? NSControlStateValueOn : NSControlStateValueOff;
    return YES;
}

- (void)pastePreferences:(id)sender {
    NSAlert *alert=[NSAlert new];
    alert.messageText=NXStorageLabel(@"Paste Settings",@"Yapıştırma ayarları",@"Configuración de pegado");
    alert.informativeText=NXStorageLabel(@"Choose the default for pasted notes.",@"Notları yapıştırırken kullanılacak varsayılanı seçin.",@"Elige cómo pegar las notas de forma predeterminada.");
    NSView *content=[[NSView alloc]initWithFrame:NSMakeRect(0,0,380,68)];
    NSPopUpButton *modes=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(0,38,378,28) pullsDown:NO];
    for (NSInteger i=0;i<5;++i) [modes addItemWithTitle:NXPasteTitle(i)];
    auto policy=NXPastePolicy(self.preferences);
    [modes selectItemAtIndex:static_cast<NSInteger>(policy.mode)];
    [modes setAccessibilityLabel:alert.messageText];
    [content addSubview:modes];
    NSButton *remember=[NSButton checkboxWithTitle:NXStorageLabel(@"Remember Paste Special choices",
        @"Özel yapıştır seçimlerini hatırla",@"Recordar opciones de pegado especial") target:nil action:nil];
    remember.frame=NSMakeRect(0,4,378,26);
    remember.state=[self.preferences[@"rememberPasteFields"] boolValue] ? NSControlStateValueOn : NSControlStateValueOff;
    [content addSubview:remember];
    alert.accessoryView=content;
    NXDialogButtons(alert);
    if ([alert runModal]!=NSAlertFirstButtonReturn) return;
    BOOL saveFields=remember.state==NSControlStateValueOn;
    if (saveFields && !NXChooseFields(policy.customFields,YES)) return;
    NSMutableDictionary *previous=self.preferences;
    self.preferences=[previous mutableCopy];
    self.preferences[@"pasteMode"]=@(modes.indexOfSelectedItem);
    self.preferences[@"rememberPasteFields"]=@(saveFields);
    if (saveFields) {
        self.preferences[@"pasteCharacters"]=@(policy.customFields.characters);
        self.preferences[@"pasteBlocks"]=@(policy.customFields.paragraphs);
        self.preferences[@"pasteLinks"]=@(policy.customFields.links);
    } else {
        [self.preferences removeObjectsForKeys:@[@"pasteCharacters",@"pasteBlocks",@"pasteLinks"]];
    }
    NSError *error=nil;
    if (![self snapshot:&error]) {
        self.preferences=previous;
        Alert(error.localizedDescription);
        return;
    }
    policy=NXPastePolicy(self.preferences);
    for (NXDocument *document in self.documents)
        Send(document.primaryEditor,NoteQu::SetPastePolicy,0,reinterpret_cast<sptr_t>(&policy));
    if (self.secondaryEditor) Send(self.secondaryEditor,NoteQu::SetPastePolicy,0,reinterpret_cast<sptr_t>(&policy));
}

- (void)pasteMode:(id)sender {
    auto policy=NXPastePolicy(self.preferences);
    policy.mode=static_cast<NoteQu::PasteMode>([sender tag]);
    [self performPaste:policy choosingFields:policy.mode==NoteQu::PasteMode::Special];
}

- (void)performPaste:(NoteQu::PastePolicy)policy choosingFields:(BOOL)choose {
    ScintillaView *view=self.current.editor;
    if (!view || !Send(view,SCI_CANPASTE)) return;
    if (choose && !NXChooseFields(policy.customFields,YES)) return;
    if (self.current.editor!=view) return;
    auto defaults=NXPastePolicy(self.preferences);
    [self dismissPasteOptions:nil];
    if (!Send(view,NoteQu::SetPastePolicy,0,reinterpret_cast<sptr_t>(&policy))) return;
    @try {
        Send(view,SCI_PASTE);
    } @finally {
        Send(view,NoteQu::SetPastePolicy,0,reinterpret_cast<sptr_t>(&defaults));
    }
    [self updatePasteOptions];
}

- (void)dismissPasteOptions:(id)sender {
    ScintillaView *view=self.pasteOwner;
    if (view && self.pasteToken && Send(view,NoteQu::GetLastPaste)==self.pasteToken)
        Send(view,NoteQu::DismissPaste);
    [self.pasteOptionsButton removeFromSuperview];
    self.pasteOwner=nil;
    self.pasteToken=0;
}

- (void)updatePasteOptions {
    ScintillaView *view=self.current.editor;
    const auto token=view && !Send(view,SCI_GETREADONLY) ? Send(view,NoteQu::GetLastPaste) : 0;
    if (self.pasteToken && (self.pasteOwner!=view || self.pasteToken!=token)) [self dismissPasteOptions:nil];
    if (!token) return;
    self.pasteOwner=view;
    self.pasteToken=token;
    if (!self.pasteOptionsButton) {
        NSButton *button=[self button:@"▾" action:@selector(showPasteOptions:) tag:0];
        button.image=[NSImage imageWithSystemSymbolName:@"doc.on.clipboard" accessibilityDescription:NXOptionsTitle()];
        button.imagePosition=NSImageLeading;
        button.bezelStyle=NSBezelStyleRounded;
        button.toolTip=NXOptionsTitle();
        [button setAccessibilityLabel:button.toolTip];
        self.pasteOptionsButton=button;
    }
    NSButton *button=self.pasteOptionsButton;
    if (button.superview!=view) [view addSubview:button];
    const auto pos=Send(view,SCI_GETCURRENTPOS);
    CGFloat x=Send(view,SCI_POINTXFROMPOSITION,0,pos);
    CGFloat y=Send(view,SCI_POINTYFROMPOSITION,0,pos);
    CGFloat height=Send(view,SCI_TEXTHEIGHT,Send(view,SCI_LINEFROMPOSITION,pos));
    const NSRect visible=view.content.visibleRect;
    button.hidden=x<0 || y+height<0 || x>NSWidth(visible) || y>=NSHeight(visible);
    if (button.hidden) return;
    y=y+height+32<NSHeight(visible) ? y+height+3 : MAX(0,y-31);
    x=MAX(0,MIN(x+4,NSWidth(visible)-55));
    button.frame=[view.content convertRect:NSMakeRect(NSMinX(visible)+x,NSMinY(visible)+y,50,28) toView:view];
}

- (void)showPasteOptions:(id)sender {
    [self updatePasteOptions];
    if (!self.pasteToken || !self.pasteOwner) return;
    NSMenu *options=[NSMenu new];
    NXAddModes(options,self,@selector(reapplyPaste:));
    NSMenu *resets=NXRichGroup(options,NXResetTitle(),@"reset.paste");
    for (const auto &command : NoteQu::commands) {
        if (command.action<NoteQu::Action::ResetBold) continue;
        NXAddAction(resets,NXRichName(command),self,@selector(resetPasted:),static_cast<NSInteger>(command.action),@(command.key));
    }
    for (NSMenu *menu in @[options,resets])
        for (NSMenuItem *item in menu.itemArray) item.representedObject=@(self.pasteToken);
    [options addItem:NSMenuItem.separatorItem];
    [self item:options title:NXStorageLabel(@"Dismiss",@"Kapat",@"Cerrar") action:@selector(dismissPasteOptions:) key:@"" tag:0];
    NSView *anchor=self.pasteOptionsButton.hidden ? self.pasteOwner : self.pasteOptionsButton;
    [options popUpMenuPositioningItem:nil atLocation:NSMakePoint(0,0) inView:anchor];
}

- (void)reapplyPaste:(NSMenuItem *)item {
    const auto token=[item.representedObject longLongValue];
    ScintillaView *view=self.pasteOwner;
    if (!view || view!=self.current.editor || !token || token!=Send(view,NoteQu::GetLastPaste)) return;
    auto policy=NXPastePolicy(self.preferences);
    policy.mode=static_cast<NoteQu::PasteMode>(item.tag);
    if (policy.mode==NoteQu::PasteMode::Special && !NXChooseFields(policy.customFields,YES)) return;
    if (view!=self.current.editor || token!=Send(view,NoteQu::GetLastPaste)) return;
    Send(view,NoteQu::ReapplyPaste,0,reinterpret_cast<sptr_t>(&policy));
    [self updatePasteOptions];
}

- (void)resetPasted:(NSMenuItem *)item {
    const auto token=[item.representedObject longLongValue];
    ScintillaView *view=self.pasteOwner;
    if (!view || view!=self.current.editor || !token || token!=Send(view,NoteQu::GetLastPaste)) return;
    if (item.tag<0 || static_cast<size_t>(item.tag)>=std::size(NoteQu::commands)) return;
    const auto &command=NoteQu::commands[item.tag];
    NoteQu::Fields fields{command.characters,command.paragraphs,false};
    if (command.action==NoteQu::Action::ResetCustom && !NXChooseFields(fields,NO)) return;
    if (view!=self.current.editor || token!=Send(view,NoteQu::GetLastPaste)) return;
    Send(view,NoteQu::ResetPaste,0,reinterpret_cast<sptr_t>(&fields));
    [self updatePasteOptions];
}
@end
