// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
//
// Found OS's boot intro art (Worn PK, 2026-11-27: "I want FOUND OS with the sample FOUND logo pop"), written into
// src/melodee/ui/boot_art.cpp. The intro is the FM-1's (Render's and Generate's): a cursor blinks, types FOUND OS,
// returns and pops into Sample Found's mark, then one credit screen in Worn PK's FM-1 words. Its mockup is
// mockups/found-os-logo (make/logo.js), and every number here is that page's, worked out the same way.
//
// The wordmark is Bricolage Grotesque set as Sample Found's masthead: condensed to 75 % width (wdth 75), SemiBold
// (wght 600), its optical size the type's size, as a browser sets it. The unit's JUCE cannot be trusted with the
// font's WOFF2 or its axes, so the letters are drawn here, on a Mac (CoreText), and the screen only tints them: the
// word, the cursor and the credit lines each as a 320 x 240 picture of white on transparency, placed where the
// screen shows them, with where each letter's typing reveals it. The credit lines are IBM Plex Sans SemiBold, the
// screen's own face (build/deps/fonts/ibmplexsans, src/melodee/dependencies.py fetches it), in capitals at 14 px with
// the screen's 0.06 em letter spacing. The mark (three bars and the sun) is drawn by the screen from its grid
// (ui/boot.cpp). Bricolage Grotesque and IBM Plex Sans are under the SIL Open Font License 1.1
// (assets/fonts/bricolage-grotesque, THIRD_PARTY.md); neither font file goes into the program.
//
// Run on a Mac, from anywhere:
//   swift tools/boot_art.swift BRICOLAGE.woff2              (Sample Found's assets/fonts/bricolage-3axis-latin.woff2)
//   swift tools/boot_art.swift BRICOLAGE.woff2 --pngs DIR   (also the three pictures as PNG files, to look at)
import CoreGraphics
import CoreText
import Foundation
import ImageIO
import UniformTypeIdentifiers

let root = URL(fileURLWithPath: #filePath).deletingLastPathComponent().deletingLastPathComponent()
let args = CommandLine.arguments
guard args.count >= 2 else { print("usage: swift tools/boot_art.swift BRICOLAGE.woff2 [--pngs DIR]"); exit(2) }
let pngDir: URL? = args.firstIndex(of: "--pngs").flatMap { $0 + 1 < args.count ? URL(fileURLWithPath: args[$0 + 1]) : nil }
let W = 320, H = 240

func fail(_ why: String) -> Never { FileHandle.standardError.write((why + "\n").data(using: .utf8)!); exit(1) }

// MARK: - The faces

func descriptor(_ path: String) -> CTFontDescriptor {
    guard let data = try? Data(contentsOf: URL(fileURLWithPath: path)) else { fail("cannot read \(path)") }
    guard let all = CTFontManagerCreateFontDescriptorsFromData(data as CFData) as? [CTFontDescriptor], let d = all.first else { fail("not a font: \(path)") }
    return d
}
func tag(_ s: String) -> Int { s.utf8.reduce(0) { $0 << 8 | Int($1) } }
let bricolage = descriptor(args[1])
let plexPath = root.appendingPathComponent("build/deps/fonts/ibmplexsans/face.ttf").path
let plex = descriptor(plexPath)
// The masthead's setting: SemiBold, condensed to 75 %, optical size the size in pixels (CSS font-optical-sizing auto).
func markFont(_ px: CGFloat) -> CTFont {
    let axes: [NSNumber: NSNumber] = [NSNumber(value: tag("wght")): 600, NSNumber(value: tag("wdth")): 75,
                                      NSNumber(value: tag("opsz")): NSNumber(value: Double(min(max(px, 12), 96)))]
    let d = CTFontDescriptorCreateCopyWithAttributes(bricolage, [kCTFontVariationAttribute: axes] as CFDictionary)
    return CTFontCreateWithFontDescriptor(d, px, nil)
}
let plexFont: CTFont = {
    let axes: [NSNumber: NSNumber] = [NSNumber(value: tag("wght")): 600]
    let d = CTFontDescriptorCreateCopyWithAttributes(plex, [kCTFontVariationAttribute: axes] as CFDictionary)
    return CTFontCreateWithFontDescriptor(d, 14, nil)
}()
let plexSpacing: CGFloat = 0.84 // 0.06 em at 14 px, the screen's capitals

func line(_ s: String, _ font: CTFont, _ spacing: CGFloat = 0) -> CTLine {
    var attrs: [NSAttributedString.Key: Any] = [kCTFontAttributeName as NSAttributedString.Key: font,
                                                kCTForegroundColorFromContextAttributeName as NSAttributedString.Key: true]
    if spacing != 0 { attrs[kCTKernAttributeName as NSAttributedString.Key] = spacing }
    return CTLineCreateWithAttributedString(NSAttributedString(string: s, attributes: attrs))
}
func width(_ s: String, _ font: CTFont, _ spacing: CGFloat = 0) -> CGFloat {
    s.isEmpty ? 0 : CGFloat(CTLineGetTypographicBounds(line(s, font, spacing), nil, nil, nil))
}
// How far a capital H reaches above the baseline, as a browser's actualBoundingBoxAscent, rounded (logo.js capOf).
func capOf(_ px: CGFloat) -> Int {
    let font = markFont(px)
    var ch: UniChar = 72, glyph: CGGlyph = 0
    CTFontGetGlyphsForCharacters(font, &ch, &glyph, 1)
    var box = CGRect.zero
    CTFontGetBoundingRectsForGlyphs(font, .horizontal, &glyph, &box, 1)
    return Int((box.maxY).rounded(.toNearestOrAwayFromZero))
}
func jsRound(_ x: CGFloat) -> Int { Int((x + 0.5).rounded(.down)) } // Math.round

// MARK: - The layout (logo.js layout("A", true)): the largest size at which the mark, a 10 px gap and FOUND OS fit 264 px

let word = "FOUND OS", gap: CGFloat = 10
var px: CGFloat = 96
while px > 12 {
    let k = CGFloat(capOf(px) - 2) / 32
    if 35 * k + gap + width(word, markFont(px)) <= 264 { break }
    px -= 1
}
let font = markFont(px)
let cap = capOf(px)
let k = CGFloat(cap - 2) / 32
let mw = 35 * k, ww = width(word, font)
let left = jsRound((CGFloat(W) - (mw + gap + ww)) / 2)
let base = jsRound(CGFloat(H) / 2 + CGFloat(cap) / 2)
let markX = left, markY = jsRound(CGFloat(H) / 2 - CGFloat(cap) / 2 + 1)
let x0 = jsRound(CGFloat(left) + mw + gap)
let chars = Array(word)
let advances = (0...chars.count).map { width(String(chars[0..<$0]), font) }
let underscore = width("_", font)

// MARK: - Drawing: white on transparency, one 320 x 240 picture each, y down as the screen's

final class Picture {
    let ctx: CGContext
    init() {
        ctx = CGContext(data: nil, width: W, height: H, bitsPerComponent: 8, bytesPerRow: W * 4, space: CGColorSpace(name: CGColorSpace.sRGB)!,
                        bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)!
        ctx.setShouldAntialias(true)
        ctx.setAllowsFontSmoothing(false)
        ctx.setShouldSmoothFonts(false)
        ctx.setAllowsFontSubpixelPositioning(true)
        ctx.setShouldSubpixelPositionFonts(true)
        ctx.setAllowsFontSubpixelQuantization(false)
        ctx.setShouldSubpixelQuantizeFonts(false)
        ctx.setFillColor(CGColor(srgbRed: 1, green: 1, blue: 1, alpha: 1))
    }
    // `s` with its baseline at `baseline` (from the top), starting at x.
    func text(_ s: String, _ font: CTFont, x: CGFloat, baseline: CGFloat, spacing: CGFloat = 0) {
        ctx.textMatrix = .identity
        ctx.textPosition = CGPoint(x: x, y: CGFloat(H) - baseline)
        CTLineDraw(line(s, font, spacing), ctx)
    }
    // Coverage 0..255, row by row from the top.
    var alpha: [UInt8] {
        let p = ctx.data!.assumingMemoryBound(to: UInt8.self)
        return (0..<(W * H)).map { p[$0 * 4 + 3] }
    }
    var image: CGImage { ctx.makeImage()! }
}

func columns(_ a: [UInt8]) -> (Int, Int)? { // first and last column with ink
    var lo = W, hi = -1
    for y in 0..<H { for x in 0..<W where a[y * W + x] > 0 { lo = min(lo, x); hi = max(hi, x) } }
    return hi < 0 ? nil : (lo, hi)
}

let wordPic = Picture()
wordPic.text(word, font, x: CGFloat(x0), baseline: CGFloat(base))
let full = wordPic.alpha
// Each letter's reveal: the column after the last ink of the first n letters, so the word cut there is exactly those
// letters as typed (logo.js draws the first n afresh): checked here, pixel for pixel.
var reveal = [x0]
for n in 1...chars.count {
    let prefix = Picture()
    prefix.text(String(chars[0..<n]), font, x: CGFloat(x0), baseline: CGFloat(base))
    let a = prefix.alpha
    let r = (columns(a)?.1 ?? (reveal.last! - 1)) + 1
    for y in 0..<H { for x in 0..<W {
        let want = x < r ? a[y * W + x] : 0
        let got = x < r ? full[y * W + x] : 0
        if abs(Int(want) - Int(got)) > 1 { fail("letter \(n): the word cut at \(r) is not its first \(n) letters (\(x), \(y))") }
        if x >= r && a[y * W + x] > 0 { fail("letter \(n): ink past its reveal \(r)") }
    } }
    reveal.append(r)
}

let cursorPic = Picture()
cursorPic.text("_", font, x: CGFloat(x0), baseline: CGFloat(base))

// The credit screen (logo.js drawCredits): the mark at 2x on top, then the lines 20 px apart, each centered, the cap
// height 10 px; IBM Plex's line set from its top as a browser's textBaseline "top" does (its ascent over the em box).
let credit: [String?] = [nil, "", "SAMPLE FOUND", "CREATED BY WORN PK", "", "FOLLOW ME ON IG", "@WORNPK AND @SMPLFND"]
let pitch = 20, markPitch = 74
var height = 10 - pitch
for l in credit { height += l == nil ? markPitch : pitch }
let creditTop = jsRound(CGFloat(H - height) / 2)
let plexAscent = CTFontGetAscent(plexFont), plexDescent = CTFontGetDescent(plexFont)
let emTop = plexAscent * 14 / (plexAscent + plexDescent) // the em box's top over the baseline
let creditPic = Picture()
var creditMarkY = creditTop
do {
    var y = creditTop
    for l in credit {
        if l == nil { creditMarkY = y; y += markPitch; continue }
        if !l!.isEmpty {
            let w = width(l!, plexFont, plexSpacing)
            creditPic.text(l!, plexFont, x: CGFloat(jsRound((CGFloat(W) - w) / 2)), baseline: CGFloat(y) + emTop, spacing: plexSpacing)
        }
        y += pitch
    }
}

// MARK: - Out

func png(_ image: CGImage) -> Data {
    let out = NSMutableData()
    let dest = CGImageDestinationCreateWithData(out as CFMutableData, UTType.png.identifier as CFString, 1, nil)!
    CGImageDestinationAddImage(dest, image, nil)
    guard CGImageDestinationFinalize(dest) else { fail("PNG") }
    return out as Data
}
func literal(_ name: String, _ data: Data, _ what: String) -> String {
    let b = data.base64EncodedString()
    var lines: [String] = []
    var at = b.startIndex
    while at < b.endIndex {
        let end = b.index(at, offsetBy: 100, limitedBy: b.endIndex) ?? b.endIndex
        lines.append("    \"" + b[at..<end] + "\"")
        at = end
    }
    return "// \(what): \(data.count) bytes of PNG.\nconst char \(name)[] =\n" + lines.joined(separator: "\n") + ";\n"
}
let pictures = [("boot_word_png", wordPic, "FOUND OS where it stands"), ("boot_cursor_png", cursorPic, "The cursor, at the word's start"),
                ("boot_credit_png", creditPic, "The credit lines")]
if let dir = pngDir {
    try? FileManager.default.createDirectory(at: dir, withIntermediateDirectories: true)
    for (name, pic, _) in pictures { try! png(pic.image).write(to: dir.appendingPathComponent(name.replacingOccurrences(of: "_png", with: ".png"))) }
}
func list(_ v: [Int]) -> String { v.map(String.init).joined(separator: ", ") }
var source = """
// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS's boot intro: FOUND OS in Bricolage Grotesque (SemiBold, condensed to 75 %), the cursor, and the credit
// lines in IBM Plex Sans, each drawn white on transparency where the screen shows it; both faces SIL Open Font
// License 1.1 (THIRD_PARTY.md). Written by tools/boot_art.swift on a Mac; run it again rather than editing this file.
#include "melodee/ui/boot_art.h"

namespace melodee::ui {

// The layout, as the mockup works it out (mockups/found-os-logo/make/logo.js): Bricolage at \(Int(px)) px, its capitals
// \(cap) px; the mark's grid unit \(k) px (its 35 x 32 grid \(String(format: "%.2f", Double(mw))) px wide); the word \(String(format: "%.2f", Double(ww))) px.
const BootLayout boot_layout {
    \(Int(px)), \(cap), \(k)f, \(markX), \(markY), \(x0), \(base), \(Double(mw))f,
    {{\(list(reveal))}},
    {{\(list(advances.map { jsRound(CGFloat(x0) + $0) }))}},
    \(jsRound(CGFloat(markX) + mw / 2 - underscore / 2)), \(creditTop), \(creditMarkY),
};


"""
for (name, pic, what) in pictures { source += literal(name, png(pic.image), what) + "\n" }
source += "} // namespace melodee::ui\n"
let out = root.appendingPathComponent("src/melodee/ui/boot_art.cpp")
try! source.write(to: out, atomically: true, encoding: .utf8)
print("wrote src/melodee/ui/boot_art.cpp: \(Int(px)) px, capitals \(cap), k \(k), mark at \(markX), \(markY), word from \(x0) on \(base)")
print("reveals \(reveal); cursor places \(advances.map { jsRound(CGFloat(x0) + $0) }); advances \(advances.map { String(format: "%.2f", Double($0)) })")
print("credit from \(creditTop), the mark at \(creditMarkY); Plex em top \(String(format: "%.2f", Double(emTop)))")
