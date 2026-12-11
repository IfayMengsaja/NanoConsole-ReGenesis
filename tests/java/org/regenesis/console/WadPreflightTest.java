package org.regenesis.console;
import java.io.*;
import java.nio.*;
import java.nio.file.Files;
final class WadPreflightTest {
    static byte[] fixture(){
        ByteBuffer b=ByteBuffer.allocate(32).order(ByteOrder.LITTLE_ENDIAN);
        b.put(new byte[]{73,87,65,68}).putInt(1).putInt(16).putInt(1234);
        b.putInt(12).putInt(4).putLong(0);
        return b.array();
    }
    static void check(File f,byte[] bytes,boolean valid)throws IOException{
        Files.write(f.toPath(),bytes);
        try{WadPreflight.inspect(f);if(!valid)throw new AssertionError("accepted invalid IWAD");}
        catch(IOException e){if(valid)throw e;}
    }
    public static void main(String[] args)throws IOException{
        File f=File.createTempFile("iwad-test",".wad");
        try{
            check(f,fixture(),true);
            byte[] bad=fixture();bad[0]=80;check(f,bad,false);
            for(int offset:new int[]{4,8,16,20}){
                bad=fixture();ByteBuffer.wrap(bad).order(ByteOrder.LITTLE_ENDIAN).putInt(offset,Integer.MAX_VALUE);check(f,bad,false);
            }
            check(f,new byte[11],false);
            System.out.println("WAD preflight Java PASS");
        }finally{f.delete();}
    }
}
