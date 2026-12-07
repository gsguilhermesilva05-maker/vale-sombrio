Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @"
using System; using System.Collections.Generic; using System.Drawing; using System.Drawing.Imaging; using System.IO;
public class HunterFrames {
 public static void Extract(string source,string output) {
 using(var sheet=new Bitmap(source)) {
 int[] rows={0,126,252,372,498,613,726,832,935,1024};
 string[] states={"Idle","Walk","Run","Jump","Fall","Attack","Punch","Hurt","Death"};
 for(int r=0;r<9;r++) {
  int[] frames=r==3?new[]{3,4,5,6}:r==4?new[]{3,4,5,6}:r==5?new[]{0,1,2,3,5,6,7,8,9,10,11,0}:r==6?new[]{0,1,2,3,4,5,6,8,11}:r==7?new[]{2,3,4,5,6,7,8,9}:new[]{0,1,2,3,4,5,6,7,8,9,10,11};
  for(int f=0;f<frames.Length;f++) {
   int col=frames[f],left=col*128,top=rows[r],bottom=rows[r+1];
   int scanLeft=Math.Max(0,left-24),scanRight=Math.Min(sheet.Width,left+160),rw=scanRight-scanLeft,rh=bottom-top;
   bool[] visited=new bool[rw*rh]; List<int> largest=new List<int>();
   for(int y=top;y<bottom;y++) for(int x=scanLeft;x<scanRight;x++) {
    int seed=(y-top)*rw+x-scanLeft; if(visited[seed]||sheet.GetPixel(x,y).A<128)continue;
    var component=new List<int>(); var queue=new Queue<int>();queue.Enqueue(seed);visited[seed]=true;
    while(queue.Count>0) {
     int k=queue.Dequeue();component.Add(k);int cx=k%rw,cy=k/rw;
     for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++) {
      int nx=cx+dx,ny=cy+dy;if(nx<0||nx>=rw||ny<0||ny>=rh)continue;
      int nk=ny*rw+nx;if(visited[nk])continue;visited[nk]=true;
      if(sheet.GetPixel(scanLeft+nx,top+ny).A>=128)queue.Enqueue(nk);
     }
    }
    if(component.Count>largest.Count)largest=component;
   }
   if(largest.Count<100)throw new Exception("Empty frame "+states[r]+f);
   bool[] mask=new bool[rw*rh]; int maxY=-1;
   foreach(int k in largest){mask[k]=true;maxY=Math.Max(maxY,top+k/rw);}
   using(var frame=new Bitmap(128,96,PixelFormat.Format32bppArgb)) {
    // Escala uniforme para toda a folha. Torso mantem a altura ao dobrar joelhos.
    // Alinha a base dos pes, preservando as proporcoes originais de cada pose.
    for(int y=0;y<96;y++) for(int x=0;x<128;x++) {
     int sx=left+80+(int)Math.Floor((x-64)/.75);
     int sy=maxY+(int)Math.Floor((y-95)/.75);
     if(sx<scanLeft||sx>=scanRight||sy<top||sy>=bottom||!mask[(sy-top)*rw+sx-scanLeft])continue;
     Color c=sheet.GetPixel(sx,sy);
     if(c.A>127) frame.SetPixel(x,y,Color.FromArgb(255,c.R,c.G,c.B));
    }
    frame.Save(Path.Combine(output,states[r]+f+".png"),ImageFormat.Png);
   }
  }
 }
 }
 }
}
"@
[HunterFrames]::Extract((Join-Path $PSScriptRoot 'HunterSource\HunterSheet.png'),(Join-Path $PSScriptRoot 'HunterSource'))
Write-Output '85 sprites transparentes extraidos em HunterSource.'
