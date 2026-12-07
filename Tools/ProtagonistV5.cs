using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;

public sealed class ProtagonistV5
{
    const string Ink = "#100A0F", Coat = "#21191E", Shade = "#191317",
        Cloth = "#261E23", Skin = "#794229", Red = "#B41C14", Ivory = "#F3D9CE";
    Graphics g;

    void Shape(string color, float border, params float[] xy)
    {
        var points = new PointF[xy.Length / 2];
        for (int i = 0; i < points.Length; ++i)
            points[i] = new PointF(xy[2*i], xy[2*i+1]);
        using (var brush = new SolidBrush(ColorTranslator.FromHtml(color)))
            g.FillPolygon(brush, points);
        if (border <= 0) return;
        using (var pen = new Pen(ColorTranslator.FromHtml(Ink), border))
        {
            pen.LineJoin = LineJoin.Round;
            g.DrawPolygon(pen, points);
        }
    }

    void Leg(float hip, float hy, float knee, float ky, float foot, float lift, bool near)
    {
        float sole = -lift;
        Shape(near ? Coat : Shade, 2.6f,
            hip-10,hy, hip+10,hy, knee+9,ky, foot+8,sole-8,
            foot-8,sole-8, knee-9,ky, hip-11,hy+12);
        Shape(near ? Cloth : Shade, 2.5f, foot-8,sole-15, foot+7,sole-15,
            foot+9,sole-9, foot+16,sole-7, foot+19,sole-4, foot+19,sole-1, foot-9,sole-1);
    }

    void Arm(float x, float y, float swing, bool near)
    {
        var saved = g.Save();
        g.TranslateTransform(x,y);
        g.RotateTransform(swing);
        Shape(near ? Coat : Shade, 2.6f, -8,-3, 5,-5, 11,2, 10,19,
            7,33, -10,34, -12,28, -11,12);
        Shape(Cloth, 2.4f, -12,29, -7,27, 5,27, 9,30, 8,38, -12,38);
        Shape(Skin, 2.3f, -9,38, 5,38, 6,48, 10,55, 10,61, 7,63,
            -5,63, -8,59, -9,49);
        Shape(Shade, 0, -9,50, 5,49, 9,54, 9,59, 6,59, 5,57, -7,59);
        if (near)
        {
            Shape(Ivory, 0, -8,4, 3,6, 2,10, -5,9, -6,15,
                -2,16, -1,14, -4,13, -3,10, 3,11, 1,20, -11,18);
        }
        g.Restore(saved);
    }

    void Body(float hip, float hy, float lean, float arm, float cloth, float crouch)
    {
        var saved = g.Save();
        g.TranslateTransform(hip,hy);
        g.RotateTransform(lean);
        // Bainha e punho atrás do sobretudo.
        Shape("#523128", 2.8f, -17,-33, -42,-70, -38,-75, -32,-73,
            -8,-37, 3,-15, -4,-12);
        Shape(Ivory, 2.2f, -43,-70, -45,-74, -43,-77, -39,-78, -36,-75, -36,-72);
        Shape("#AD938B", 1.8f, -32,-48, -20,-56, -18,-53, -30,-45);
        Arm(15,-42,arm * -.8f,false);
        Shape(Cloth, 2.8f, -21,-49, -9,-57, 8,-56, 21,-42, 19,-2,
            23,7, -22,7, -23,-8);
        Shape(Shade, 0, -14,-54, 14,-55, 16,-49, 8,-45, -6,-45, -16,-49);
        Shape("#563127", 2.2f, -19,-6, 21,-6, 22,1, -20,1);
        Shape("#BA9F94", 1.3f, 2,-8, 12,-8, 12,2, 2,2);
        Shape("#553129", 0, 4,-6, 10,-6, 10,0, 4,0);
        float hem = 59 - 29*crouch;
        Shape(Coat, 3, 15,-53, 23,-46, 23,-13, 28,20, 35+cloth,hem-3,
            28+cloth,hem, 20+cloth,hem-1, 16,21, 12,-13);
        Shape(Red, 0, 17,-46, 19,-43, 20,-15, 25,19, 31+cloth,hem-1,
            28+cloth,hem, 21,19, 16,-15);
        Shape(Coat, 3, -31,-47, -23,-54, -7,-46, -5,-27, -10,5,
            -19+cloth,hem+2, -33+cloth,hem-3, -47+cloth,hem-10, -31,10);
        Shape(Red, 0, -9,-48, -6,-46, -5,-27, -10,5, -19+cloth,hem+2,
            -22+cloth,hem+1, -14,3, -8,-27);
        Shape(Red, 2.7f, -28,-62, -17,-60, -5,-56, -8,-44, -18,-50, -28,-54);
        Shape(Red, 2.7f, 12,-58, 24,-53, 16,-42, 12,-48);
        Arm(-25,-43,arm,true);

        Shape(Skin, 2.7f, -20,-83, -14,-91, 5,-92, 19,-84, 19,-64,
            15,-59, 6,-57, -7,-58, -15,-63, -19,-66, -23,-68, -24,-73);
        Shape(Coat, 2.8f, -24,-71, -27,-77, -27,-88, -24,-95, -19,-101,
            -12,-105, -2,-106, 7,-105, 14,-101, 19,-95, 21,-88,
            21,-83, -6,-83, -6,-77, -10,-77, -10,-72,
            -13,-72, -14,-75, -20,-75, -22,-71);
        Shape("#6A3825", 0, 11,-65, 16,-67, 18,-65, 15,-61, 6,-59, -3,-60);
        Shape(Ink, 0, -4,-75, -3,-77, 5,-76, 7,-74, 5,-73, 5,-68, -4,-68);
        Shape(Ivory, 0, -4,-74, 0,-74, 0,-68, -4,-68);
        Shape(Ink, 0, 13,-75, 19,-76, 19,-68, 13,-68);
        Shape(Ivory, 0, 16,-74, 19,-74, 19,-68, 16,-68);
        g.Restore(saved);
    }

    void Frame(string file, string state, float t)
    {
        double phase = t * 2 * Math.PI;
        float wave = (float)Math.Cos(phase);
        float swing = (float)Math.Sin(phase);
        float crouch = 0, stride = 0, step = 0, lean = 0, arm = 0, recoil = 0, drop = 0;
        float cloth = 1.5f * swing, nearLift = 0, farLift = 0;
        switch (state)
        {
            case "Idle": drop = 1.4f * (.5f - .5f*wave); break;
            case "Run": stride = 47; step = 25; lean = 15; arm = -35*wave; cloth = -9+4*swing; break;
            case "Walk": stride = 34; step = 13; lean = 4; arm = -20*wave; cloth = 3*swing; break;
            case "CrouchWalk": crouch = 1; stride = 22; step = 6; arm = -9*wave; break;
            case "CrouchIdle": crouch = 1; drop = 1.1f * (.5f-.5f*wave); break;
            case "CrouchDown": crouch = t*t*(3-2*t); break;
            case "Jump": crouch = .32f*(1-t); lean = 8; arm = -20-18*t;
                nearLift = 5+20*t; farLift = 3+8*t; cloth = -7; break;
            case "Fall": crouch = .22f; lean = 4-6*t; arm = 26+10*t;
                nearLift = 6+5*t; farLift = 12-5*t; cloth = -6+11*t; break;
            case "Land": crouch = .34f*(1-t); arm = 12*(1-t); break;
            case "Hurt": lean = -13*swingAbs(t); arm = 18*swingAbs(t); recoil = -5*swingAbs(t); break;
        }
        if (stride > 0)
        {
            nearLift = Math.Max(0,swing)*step;
            farLift = Math.Max(0,-swing)*step;
            drop += 3*Math.Abs(wave);
        }
        float travel = stride * (1 - 4*Math.Min(t,1-t));
        float hipsY = -72 + 32*crouch + drop;
        float hipsX = -15*crouch + recoil;
        using (var bitmap = new Bitmap(768,512))
        {
            using (g = Graphics.FromImage(bitmap))
            {
                g.SmoothingMode = SmoothingMode.AntiAlias;
                g.TranslateTransform(384,416);
                g.ScaleTransform(2,2);
                if (state == "Death")
                {
                    float a = 1-(1-t)*(1-t);
                    g.TranslateTransform(62*a,-20*a);
                    g.RotateTransform(-86*a);
                }
                Leg(hipsX+9, hipsY, 17+crouch*8+travel*.5f, -35+crouch*14-farLift*.35f,
                    17+travel, farLift, false);
                Leg(hipsX-9, hipsY, -10+crouch*19-travel*.5f, -36+crouch*14-nearLift*.35f,
                    -16-travel, nearLift, true);
                Body(hipsX, hipsY, lean+7*crouch, arm, cloth, crouch);
            }
            using (var result = new Bitmap(256,224))
            using (var target = Graphics.FromImage(result))
            {
                target.CompositingMode = CompositingMode.SourceCopy;
                target.InterpolationMode = InterpolationMode.HighQualityBicubic;
                int top = 0;
                if (state == "Death")
                {
                    for (int y = bitmap.Height-1; y >= 0; --y)
                    {
                        bool occupied = false;
                        for (int x = 128; x < 640 && !occupied; ++x)
                            occupied = bitmap.GetPixel(x,y).A > 32;
                        if (occupied) { top = y-415; break; }
                    }
                }
                target.DrawImage(bitmap,new Rectangle(0,0,256,224),128,top,512,448,GraphicsUnit.Pixel);
                result.Save(file,ImageFormat.Png);
            }
        }
    }

    static float swingAbs(float t) { return (float)Math.Sin(Math.PI*t); }

    public static void Render(string output)
    {
        Directory.CreateDirectory(output);
        string[] states = {"Idle","Walk","Run","Jump","Fall","Land","CrouchDown","CrouchIdle","CrouchWalk","Hurt","Death"};
        int[] counts = {8,12,12,6,5,5,7,6,10,8,12};
        var art = new ProtagonistV5();
        for (int i=0; i<states.Length; ++i)
        {
            string state = states[i];
            bool loop = state == "Idle" || state == "Walk" || state == "Run" ||
                state == "CrouchIdle" || state == "CrouchWalk";
            for (int f=0; f<counts[i]; ++f)
                art.Frame(Path.Combine(output,state+f+".png"), state, (float)f/(counts[i]-(loop?0:1)));
        }
    }
}
