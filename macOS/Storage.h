// Copyright (C) 2026 Berk Kivircik. SPDX-License-Identifier: GPL-3.0-only
// Native macOS storage, created 2026-11-01.
#import <Foundation/Foundation.h>
#include "NoteQuDocumentCodec.h"
#include "NoteQuTransfer.h"

NSDictionary *NXDecodeSession(NSData *data);
NSError *NXError(NSString *message);
NSString *NXStorageLabel(NSString *english, NSString *turkish, NSString *spanish);
NSData *NXDigest(NSData *data);
NSString *NXCanonicalPath(NSString *path);
BOOL NXWrite(NSData *data, NSString *path, NSError **error);
// Empty expectedHash means the destination must still be absent.
BOOL NXWriteChecked(NSData *data, NSString *path, NSData *expectedHash, NSError **error);
BOOL NXNativePath(NSString *path);
void NXDocumentHash(std::uint8_t *out, const void *bytes, size_t size);
BOOL NXDecodeDocument(NSData *bytes, NoteQu::RichDocument &note, NSError **error);
NSData *NXEncodeDocument(NSData *text, NoteQu::State state, NoteQu::Version version, NSError **error);
BOOL NXReadLegacyFormatting(NSString *path, NSData *text, NoteQu::State &state);
NSString *NXSaveName(NSString *title, BOOL native);
NSData *NXCompanion(NSData *text, const NoteQu::State &state);
BOOL NXReadCompanion(NSData *bytes, NSData *text, NoteQu::State &state);
BOOL NXOwnedCompanion(NSData *bytes);

@interface NXStorage : NSObject
@property(nonatomic, readonly) NSString *directory;
@property(nonatomic, readonly) BOOL recoveredPrevious;
- (instancetype)initWithDirectory:(NSString *)directory error:(NSError **)error;
- (NSDictionary *)load:(NSError **)error;
- (BOOL)save:(NSDictionary *)session error:(NSError **)error;
@end
