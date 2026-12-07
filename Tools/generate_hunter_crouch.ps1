$ErrorActionPreference = 'Stop'
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;

public static class HunterCrouchFrames
{
    private struct Joint
    {
        public double X, Y;
        public Joint(double x, double y) { X = x; Y = y; }
        public static Joint operator +(Joint a, Joint b) { return new Joint(a.X + b.X, a.Y + b.Y); }
        public static Joint operator -(Joint a, Joint b) { return new Joint(a.X - b.X, a.Y - b.Y); }
        public static Joint operator *(Joint a, double k) { return new Joint(a.X * k, a.Y * k); }
        public double Length { get { return Math.Sqrt(X * X + Y * Y); } }
        public double Angle { get { return Math.Atan2(Y, X); } }
    }

    private static Joint Rotate(Joint p, double a)
    {
        return new Joint(p.X * Math.Cos(a) - p.Y * Math.Sin(a), p.X * Math.Sin(a) + p.Y * Math.Cos(a));
    }

    // Rigid pixel cutouts preserve local proportions through every pose.
    private static void Piece(Bitmap source, Bitmap target, Joint from, Joint to, double angle, Func<int, int, bool> mask)
    {
        for (int y = 0; y < target.Height; y++)
        for (int x = 25; x < 110; x++)
        {
            Joint p = Rotate(new Joint(x, y) - to, -angle) + from;
            int sx = (int)Math.Round(p.X), sy = (int)Math.Round(p.Y);
            if (sx < 0 || sx >= source.Width || sy < 0 || sy >= source.Height || !mask(sx, sy)) continue;
            Color c = source.GetPixel(sx, sy);
            if (c.A >= 128) target.SetPixel(x, y, c);
        }
    }

    private static void Leg(Bitmap source, Bitmap target, bool near, double depth, double breath, double stride, double lift)
    {
        var hip = near ? new Joint(65, 58) : new Joint(73, 57);
        var knee = near ? new Joint(61, 74) : new Joint(75, 74);
        var ankle = near ? new Joint(59, 89) : new Joint(77, 89);
        var posedHip = hip + new Joint(-7 * depth, 17 * depth + breath);
        var posedAnkle = ankle + new Joint(stride, (near ? 0 : 1) - lift);
        double thigh = (knee - hip).Length, shin = (ankle - knee).Length;
        Joint axis = posedAnkle - posedHip;
        double distance = axis.Length;
        Joint direction = axis * (1 / distance);
        double offset = (thigh * thigh - shin * shin + distance * distance) / (2 * distance);
        double bend = Math.Sqrt(Math.Max(0, thigh * thigh - offset * offset));
        Joint posedKnee = posedHip + direction * offset + new Joint(direction.Y, -direction.X) * bend;

        Piece(source, target, ankle, posedAnkle, 0,
            (x, y) => y >= (near ? 87 : 88) && (near ? x >= 52 && x < 70 : x >= 70 && x <= 88));
        Piece(source, target, knee, posedKnee, (posedAnkle - posedKnee).Angle - (ankle - knee).Angle,
            (x, y) => y >= 71 && y <= 90 && (near ? x >= 54 && x <= 66 : x >= 70 && x <= 80));
        Piece(source, target, hip, posedHip, (posedKnee - posedHip).Angle - (knee - hip).Angle,
            (x, y) => y >= 54 && y <= 77 && (near ?
                x >= (y < 69 ? 59 : 56) && x <= (y < 69 ? 71 : 66) :
                x >= (y < 69 ? 69 : 70) && x <= 79));
    }

    private static void Draw(Bitmap source, string file, double depth, double breath, double stride, double nearLift, double farLift)
    {
        if (depth == 0)
        {
            source.Save(file, ImageFormat.Png);
            return;
        }

        using (var frame = new Bitmap(source.Width, source.Height, PixelFormat.Format32bppArgb))
        {
            var waist = new Joint(67, 57);
            var waistPose = waist + new Joint(-7 * depth, 17 * depth + breath);
            var neck = new Joint(68, 29);
            double lean = .23 * depth;
            var neckPose = waistPose + Rotate(neck - waist, lean);
            var tail = new Joint(57, 55);
            var tailPose = waistPose + Rotate(tail - waist, lean);
            Leg(source, frame, false, depth, breath, -stride, farLift);
            Leg(source, frame, true, depth, breath, stride, nearLift);

            // The coat hangs from the waist and swings independently of the knees.
            Piece(source, frame, tail, tailPose, .36 * depth + stride * .018,
                (x, y) => y >= 54 && y <= 84 && x < (y < 64 ? 61 : y < 72 ? 59 : 55));
            Piece(source, frame, waist, waistPose, .54 * depth - stride * .012,
                (x, y) => y >= 55 && y <= 82 && x >= (y < 70 ? 78 : 80));
            Piece(source, frame, waist, waistPose, lean,
                (x, y) => y >= 29 && (y <= 59 || (y <= 65 && (x < 57 || x > 80))));
            Piece(source, frame, neck, neckPose, 0, (x, y) => y <= 30);
            frame.Save(file, ImageFormat.Png);
        }
    }

    public static void Generate(string input, string output)
    {
        Directory.CreateDirectory(output);
        using (var source = new Bitmap(input))
        {
            double[] depths = { 0, .09, .29, .60, .87, 1 };
            for (int i = 0; i < depths.Length; i++)
                Draw(source, Path.Combine(output, "CrouchDown" + i + ".png"), depths[i], 0, 0, 0, 0);
            double[] breath = { 0, -.35, -.8, -1, -.7, -.25 };
            for (int i = 0; i < breath.Length; i++)
                Draw(source, Path.Combine(output, "CrouchIdle" + i + ".png"), 1, breath[i], 0, 0, 0);
            double[] stride = { 5, 2, -2, -5, -6, -3, 1, 4 };
            double[] nearLift = { 0, 0, 0, 0, 0, 3, 5, 3 };
            double[] farLift = { 0, 3, 5, 3, 0, 0, 0, 0 };
            for (int i = 0; i < stride.Length; i++)
                Draw(source, Path.Combine(output, "CrouchWalk" + i + ".png"), 1,
                    i % 4 == 2 ? -.75 : 0, stride[i], nearLift[i], farLift[i]);
        }
    }
}
'@
[HunterCrouchFrames]::Generate((Join-Path $PSScriptRoot 'HunterSource\Idle0.png'), (Join-Path $PSScriptRoot 'HunterCrouch'))
