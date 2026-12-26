package org.diasurgical.devilutionx;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;

public final class ActorWorkshopInputTest {
    private static void check(boolean b) { if(!b)throw new AssertionError(); }
    private static void rejects(Runnable r) {
        try { r.run(); } catch(IllegalArgumentException ok) {return;} throw new AssertionError();
    }
    public static void main(String[] args) {
        check(ActorWorkshopInput.viewIndex("view0.png")==0);
        check(ActorWorkshopInput.viewIndex("VIEW7.PNG")==7);
        check(ActorWorkshopInput.viewIndex("view8.png")==-1);
        check(ActorWorkshopInput.viewIndex("view00.png")==-1);
        byte[] bottom=ActorWorkshopInput.normalize(64,64,(x,y)->y>=32?255:0);
        for(int i=0;i<bottom.length;++i)check(bottom[i]==(i<512?'1':'0'));
        byte[] top=ActorWorkshopInput.normalize(32,32,(x,y)->y<16?128:127);
        for(int i=0;i<top.length;++i)check(top[i]==(i<512?'0':'1'));
        rejects(()->ActorWorkshopInput.normalize(31,31,(x,y)->0));
        rejects(()->ActorWorkshopInput.normalize(64,32,(x,y)->0));
        rejects(()->ActorWorkshopInput.normalize(32,32,(x,y)->255));
        rejects(()->ActorWorkshopInput.normalize(32,32,(x,y)->0));
        byte[][] masks=new byte[8][];
        Arrays.fill(masks,bottom);
        byte[] text=ActorWorkshopInput.encode(masks);
        check(text.length==9+8*32*33);
        check(new String(text,StandardCharsets.US_ASCII).startsWith("AWINPUT1\n1111"));
        byte[][] colors=new byte[8][];
        Arrays.fill(colors,ActorWorkshopInput.normalizeColor(64,(x,y)->y>=32?0xffff0000:0));
        check(ActorWorkshopInput.encodeColors(colors,masks).length==9+8*32*32*4);
        masks[7]=null;rejects(()->ActorWorkshopInput.encode(masks));
        check(ActorWorkshopInput.recipeEnvelope("AW1 test 0\n".getBytes(StandardCharsets.US_ASCII)));
        check(!ActorWorkshopInput.recipeEnvelope("AW3 test".getBytes(StandardCharsets.US_ASCII)));
        check(!ActorWorkshopInput.recipeEnvelope(new byte[65537]));
        System.out.println("ActorWorkshopInput transport checks passed");
    }
}
