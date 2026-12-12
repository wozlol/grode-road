import Foundation
import CoreText
import CoreGraphics
// Renders a title in Montserrat at weight 100 into an 8-bit coverage map, written as a C array.
// swift mk_title.swift Montserrat-VariableFont_wght.ttf ../src/gr_title.h "GRODE ROAD" TITLE
let url = URL(fileURLWithPath: CommandLine.arguments[1]) as CFURL
let descs = CTFontManagerCreateFontDescriptorsFromURL(url) as! [CTFontDescriptor]
let wghtTag = 0x77676874
let attrs: [CFString: Any] = [kCTFontVariationAttribute: [wghtTag: 100.0]]
let d = CTFontDescriptorCreateCopyWithAttributes(descs[0], attrs as CFDictionary)
let size: CGFloat = 120
let font = CTFontCreateWithFontDescriptor(d, size, nil)
let text = CommandLine.arguments[3]
let pre = CommandLine.arguments[4]
let s = NSAttributedString(string: text, attributes: [NSAttributedString.Key(kCTFontAttributeName as String): font, NSAttributedString.Key(kCTKernAttributeName as String): 34.0, NSAttributedString.Key(kCTForegroundColorAttributeName as String): CGColor(gray: 1, alpha: 1)])
let line = CTLineCreateWithAttributedString(s)
var asc: CGFloat = 0, desc: CGFloat = 0, lead: CGFloat = 0
let w = CTLineGetTypographicBounds(line, &asc, &desc, &lead) - 34
let W = Int(ceil(w)) + 8, H = Int(ceil(asc * 0.78)) + 10   // capitals only: no space for descenders
var px = [UInt8](repeating: 0, count: W * H)
let ctx = CGContext(data: &px, width: W, height: H, bitsPerComponent: 8, bytesPerRow: W, space: CGColorSpaceCreateDeviceGray(), bitmapInfo: CGImageAlphaInfo.none.rawValue)!
ctx.setFillColor(gray: 1, alpha: 1)
ctx.setShouldAntialias(true)
ctx.textPosition = CGPoint(x: 4, y: 5)
CTLineDraw(line, ctx)
var out = "// \(text) in Montserrat Thin (SIL Open Font License), as coverage 0 to 255, top row first. Made by tools/mk_title.swift.\n"
out += "#define \(pre)_W \(W)\n#define \(pre)_H \(H)\nstatic const unsigned char \(pre)_PX[] = {"
for y in 0..<H { out += "\n"; for x in 0..<W { out += "\(px[y * W + x]),"} }
out += "\n};\n"
try! out.write(toFile: CommandLine.arguments[2], atomically: true, encoding: .utf8)
print(W, H)
