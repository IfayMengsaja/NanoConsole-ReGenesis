// SPDX-License-Identifier: GPL-2.0-or-later
package org.regenesis.console;
import java.io.*;
/** Structural checks only. Does not make arbitrary WADs safe or playable. */
final class WadPreflight {
    static final long MAX_BYTES=64L*1024*1024;
    static final int MAX_LUMPS=131072;
    private static int le(RandomAccessFile f)throws IOException{return Integer.reverseBytes(f.readInt());}
    static void inspect(File file)throws IOException{
        if(!file.isFile())throw new IOException("IWAD must be a regular file");
        try(RandomAccessFile f=new RandomAccessFile(file,"r")){
            long size=f.length();
            if(size<12||size>MAX_BYTES||f.readInt()!=0x49574144)throw new IOException("Standalone IWAD required (not PWAD/ZIP)");
            int count=le(f),offset=le(f);
            if(count<1||count>MAX_LUMPS||offset<12||offset>size||16L*count>size-offset)throw new IOException("Invalid IWAD directory");
            f.seek(offset);
            for(int i=0;i<count;i++){
                int pos=le(f),len=le(f);
                if(len<0||(len>0&&(pos<12||pos>size||len>size-pos)))throw new IOException("Invalid IWAD lump "+i);
                f.readLong();
            }
        }
    }
}
