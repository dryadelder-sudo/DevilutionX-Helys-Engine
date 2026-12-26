package org.diasurgical.devilutionx;

import java.nio.charset.StandardCharsets;
import java.util.Locale;

/** Platform-independent, bounded silhouette interchange. No asset database access. */
public final class ActorWorkshopInput {
    public static final int SIDE = 32, VIEWS = 8, MAX_SIDE = 2048, MAX_RECIPE = 65536;
    private ActorWorkshopInput() {}
    @FunctionalInterface public interface Alpha { int at(int x, int y); }

    // Explicit calibrated view order, no guessing based on selection order.
    public static int viewIndex(String name) {
        String n = name.toLowerCase(Locale.ROOT);
        if (n.length() != 9 || !n.startsWith("view") || !n.endsWith(".png")) return -1;
        int i = n.charAt(4) - '0';
        return i >= 0 && i < VIEWS ? i : -1;
    }

    // Canonical AWINPUT1 rows run from bottom (z=0) to top. PNG rows run
    // top to bottom. Sample pixel centers deterministically, no per-view crop
    // or scale inference. All eight views must already be aligned.
    public static byte[] normalize(int width, int height, Alpha alpha) {
        if(width != height || width < SIDE || width > MAX_SIDE)
            throw new IllegalArgumentException("dimensions");
        byte[] mask = new byte[SIDE * SIDE];
        int solid = 0;
        for(int z=0;z<SIDE;++z) for(int x=0;x<SIDE;++x) {
            int px = (2*x+1)*width/(2*SIDE);
            int py = height-1-(2*z+1)*height/(2*SIDE);
            boolean filled = alpha.at(px,py) >= 128;
            mask[z*SIDE+x] = (byte)(filled ? '1' : '0');
            if(filled) ++solid;
        }
        if(solid == 0 || solid == SIDE*SIDE)
            throw new IllegalArgumentException("empty_or_opaque_mask");
        return mask;
    }

    public static byte[] encode(byte[][] masks) {
        if(masks.length != VIEWS) throw new IllegalArgumentException("view_count");
        byte[] header = "AWINPUT1\n".getBytes(StandardCharsets.US_ASCII);
        byte[] result = new byte[header.length+VIEWS*SIDE*(SIDE+1)];
        System.arraycopy(header,0,result,0,header.length);
        int p=header.length;
        for(byte[] mask:masks) {
            if(mask==null || mask.length != SIDE*SIDE) throw new IllegalArgumentException("missing_view");
            int solid=0;
            for(int z=0;z<SIDE;++z) {
                for(int x=0;x<SIDE;++x) {
                    byte value=mask[z*SIDE+x];
                    if(value!='0'&&value!='1')throw new IllegalArgumentException("mask_value");
                    if(value=='1')++solid;
                    result[p++]=value;
                }
                result[p++]='\n';
            }
            if(solid==0||solid==SIDE*SIDE)throw new IllegalArgumentException("empty_or_opaque_mask");
        }
        return result;
    }

    @FunctionalInterface public interface Argb { int at(int x,int y); }
    public static byte[] normalizeColor(int size,Argb pixel) {
        if(size<SIDE||size>MAX_SIDE)throw new IllegalArgumentException("dimensions");
        byte[] color=new byte[SIDE*SIDE*4];
        for(int z=0;z<SIDE;++z)for(int x=0;x<SIDE;++x){
            int p=pixel.at((2*x+1)*size/(2*SIDE),size-1-(2*z+1)*size/(2*SIDE));
            int i=(z*SIDE+x)*4;color[i]=(byte)(p>>>16);color[i+1]=(byte)(p>>>8);
            color[i+2]=(byte)p;color[i+3]=(byte)(p>>>24);
        }
        return color;
    }
    public static byte[] encodeColors(byte[][] views,byte[][] masks) {
        if(views.length!=VIEWS||masks.length!=VIEWS)throw new IllegalArgumentException("view_count");
        byte[] header="AWCOLOR1\n".getBytes(StandardCharsets.US_ASCII);
        byte[] out=new byte[header.length+VIEWS*SIDE*SIDE*4];
        System.arraycopy(header,0,out,0,header.length);
        for(int d=0;d<VIEWS;++d){
            if(views[d]==null||views[d].length!=SIDE*SIDE*4||masks[d]==null||masks[d].length!=SIDE*SIDE)
                throw new IllegalArgumentException("color_view");
            for(int i=0;i<SIDE*SIDE;++i)
                if(((views[d][i*4+3]&255)>=128)!=(masks[d][i]=='1'))
                    throw new IllegalArgumentException("color_mask_mismatch");
            System.arraycopy(views[d],0,out,header.length+d*SIDE*SIDE*4,views[d].length);
        }
        return out;
    }
    public static boolean recipeEnvelope(byte[] bytes) {
        // This is only transport validation; the native strict decoder owns
        // seed identity, count, parameter range and replay validation.
        return bytes.length>=4&&bytes.length<=MAX_RECIPE
            &&bytes[0]=='A'&&bytes[1]=='W'&&(bytes[2]=='1'||bytes[2]=='2')&&bytes[3]==' ';
    }
}
