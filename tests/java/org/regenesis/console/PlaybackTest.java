package org.regenesis.console;
import java.io.IOException;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicLong;

public final class PlaybackTest {
    static void check(boolean b) { if (!b) throw new AssertionError(); }
    interface Checked { void run() throws Exception; }
    static void fails(Checked c) throws Exception { try { c.run(); } catch(IOException expected) { return; } throw new AssertionError("Expected failure"); }
    public static void main(String[] args) throws Exception {
        PlaybackClock c = new PlaybackClock(50,0);
        check(c.next(5_000_000)==15_000_000); check(c.next(23_000_000)==17_000_000);
        check(c.next(200_000_000)==20_000_000); check(c.stalls()==1); check(c.remaining(210_000_000)==10_000_000);
        c.reset(500_000_000); check(c.next(501_000_000)==19_000_000);
        PlaybackClock ntsc = new PlaybackClock(59.7275,0); long now=0;
        for(int i=0;i<3600;i++) now+=ntsc.next(now);
        check(Math.abs(now-3600e9/59.7275)<3600);
        short[] data={1,2,3,4,5,6}; AtomicInteger calls=new AtomicInteger(); AtomicLong t=new AtomicLong();
        check(AudioPump.drain(data,6,(a,o,n)->{int call=calls.getAndIncrement();check(a==data);check(o==(call==0?0:2));return call==0?2:call==1?0:4;},()->false,t::get,()->t.addAndGet(2_000_000)));
        check(calls.get()==3);
        fails(()->AudioPump.drain(data,6,(a,o,n)->0,()->false,t::get,()->t.addAndGet(50_000_000)));
        fails(()->AudioPump.drain(data,6,(a,o,n)->-1,()->false,t::get,()->{}));
        fails(()->AudioPump.drain(data,3,(a,o,n)->n,()->false,t::get,()->{}));
        fails(()->AudioPump.drain(data,6,(a,o,n)->1,()->false,t::get,()->{}));
        check(!AudioPump.drain(data,6,(a,o,n)->{throw new AssertionError();},()->true,t::get,()->{}));
        System.out.println("Playback clock (including 3600 frames), PCM partial writes, cancellation, timeout and invalid input: PASS");
    }
}
