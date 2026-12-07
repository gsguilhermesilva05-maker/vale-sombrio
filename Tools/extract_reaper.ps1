Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System; using System.Drawing; using System.Drawing.Imaging; using System.IO;
public class ReaperFrames {
 public static void Extract(string source,string output) {
  using(var sheet=new Bitmap(source)) {
   string[] states={"Idle","Walk","Attack","Hurt","Death"};
   for(int r=0;r<5;r++) for(int f=0;f<6;f++) {
    int left=f*229,top=r*229,bottom=(r+1)*229,baseY=top;
    for(int y=top;y<bottom;y++)for(int x=left;x<left+229;x++)if(sheet.GetPixel(x,y).A>180)baseY=y;
    baseY-=2;
    using(var frame=new Bitmap(128,128,PixelFormat.Format32bppArgb)) {
     for(int y=0;y<128;y++)for(int x=0;x<128;x++) {
      int sx=left+145+(x-64)*2,sy=baseY+(y-127)*2;
      if(sx<left||sx>=left+229||sy<top||sy>baseY)continue;
      Color c=sheet.GetPixel(sx,sy);
      if(c.A>180)frame.SetPixel(x,y,Color.FromArgb(255,c.R,c.G,c.B));
     }
     frame.Save(Path.Combine(output,states[r]+f+".png"),ImageFormat.Png);
    }
   }
  }
 }
}
'@
[ReaperFrames]::Extract((Join-Path $PSScriptRoot 'ReaperSource\ReaperSheet.png'),(Join-Path $PSScriptRoot 'ReaperSource'))
