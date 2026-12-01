// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
//
// FOUND OS for the web page's header (src/melodee/web/static/wordmark.svg), as the boot draws it
// (tools/boot_art.swift): Bricolage Grotesque SemiBold condensed to 75 % (wght 600, wdth 75), its optical size the
// size it is set at. The letters are written out as one outline, so the page needs no font file for them. The box
// is the capitals' height by the word's width, so the page can center the capitals in the header's cell.
//
// Usage (on a Mac, as boot_art.swift is run):
//   swift tools/web_wordmark.swift BRICOLAGE.woff2 > src/melodee/web/static/wordmark.svg
// BRICOLAGE.woff2 is Sample Found's assets/fonts/bricolage-3axis-latin.woff2 (assets/fonts/bricolage-grotesque).
import CoreText
import Foundation

let args = CommandLine.arguments
guard args.count >= 2, let data = try? Data(contentsOf: URL(fileURLWithPath: args[1])),
      let all = CTFontManagerCreateFontDescriptorsFromData(data as CFData) as? [CTFontDescriptor], let face = all.first
else { FileHandle.standardError.write("usage: swift tools/web_wordmark.swift BRICOLAGE.woff2\n".data(using: .utf8)!); exit(2) }

let px: CGFloat = 29 // the header's size, as the mockup set it (mockups/found-os-web/fos.css, .wm)
func tag(_ s: String) -> Int { s.utf8.reduce(0) { $0 << 8 | Int($1) } }
let axes: [NSNumber: NSNumber] = [NSNumber(value: tag("wght")): 600, NSNumber(value: tag("wdth")): 75,
                                  NSNumber(value: tag("opsz")): NSNumber(value: Double(px))]
let font = CTFontCreateWithFontDescriptor(CTFontDescriptorCreateCopyWithAttributes(face, [kCTFontVariationAttribute: axes] as CFDictionary), px, nil)
let word = "FOUND OS"
let line = CTLineCreateWithAttributedString(NSAttributedString(string: word, attributes: [kCTFontAttributeName as NSAttributedString.Key: font]))
let cap = CTFontGetCapHeight(font)
var out = ""
func n(_ v: CGFloat) -> String { String(format: "%.2f", v).replacingOccurrences(of: ".00", with: "") }
var right: CGFloat = 0
for run in (CTLineGetGlyphRuns(line) as! [CTRun]) {
    let count = CTRunGetGlyphCount(run)
    var glyphs = [CGGlyph](repeating: 0, count: count), at = [CGPoint](repeating: .zero, count: count)
    CTRunGetGlyphs(run, CFRange(location: 0, length: count), &glyphs)
    CTRunGetPositions(run, CFRange(location: 0, length: count), &at)
    for i in 0..<count {
        guard let path = CTFontCreatePathForGlyph(font, glyphs[i], nil) else { continue }
        let x0 = at[i].x
        right = max(right, x0 + path.boundingBoxOfPath.maxX)
        path.applyWithBlock { e in
            let p = e.pointee.points
            func pt(_ k: Int) -> String { n(x0 + p[k].x) + " " + n(cap - p[k].y) }
            switch e.pointee.type {
            case .moveToPoint: out += "M" + pt(0)
            case .addLineToPoint: out += "L" + pt(0)
            case .addQuadCurveToPoint: out += "Q" + pt(0) + " " + pt(1)
            case .addCurveToPoint: out += "C" + pt(0) + " " + pt(1) + " " + pt(2)
            case .closeSubpath: out += "Z"
            @unknown default: break
            }
        }
    }
}
print("<svg class=\"wm\" xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 \(n(right)) \(n(cap))\" width=\"\(n(right))\" height=\"\(n(cap))\" role=\"img\" aria-label=\"Found OS\"><path fill=\"currentColor\" d=\"\(out)\"/></svg>")
