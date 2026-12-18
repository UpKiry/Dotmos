import AppKit
for name in CommandLine.arguments.dropFirst(){
 let rows=try JSONSerialization.jsonObject(with:Data(contentsOf:URL(fileURLWithPath:"build/frames/"+name+".json"))) as! [[Any]]
 let b=NSBitmapImageRep(bitmapDataPlanes:nil,pixelsWide:640,pixelsHigh:480,bitsPerSample:8,samplesPerPixel:4,hasAlpha:true,isPlanar:false,colorSpaceName:.deviceRGB,bytesPerRow:0,bitsPerPixel:0)!
 NSGraphicsContext.current=NSGraphicsContext(bitmapImageRep:b)
 func color(_ v:Int)->NSColor {NSColor(srgbRed:CGFloat(v>>16)/255,green:CGFloat(v>>8&255)/255,blue:CGFloat(v&255)/255,alpha:1)}
 for r in rows.sorted(by:{($0[4] is Int) && ($1[4] is String)}){
 let x=r[0] as! Int,y=r[1] as! Int,w=r[2] as! Int,h=r[3] as! Int
 if let c=r[4] as? Int {color(c).setFill();NSRect(x:x,y:480-y-h,width:w,height:h).fill()}
 else {let a=NSAttributedString(string:r[4] as! String,attributes:[.font:NSFont.monospacedDigitSystemFont(ofSize:CGFloat(w),weight:.medium),.foregroundColor:color(h)])
 a.draw(at:NSPoint(x:CGFloat(x),y:480-CGFloat(y)-CGFloat(w)/2-a.size().height/2))}
 }
 NSGraphicsContext.current?.flushGraphics()
 try b.representation(using:.png,properties:[:])!.write(to:URL(fileURLWithPath:"build/screens/"+name+".png"))
}
