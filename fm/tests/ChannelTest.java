// SPDX-License-Identifier: Apache-2.0
// Host test with the compiled FMRadio classes, generated Binder API and Android 9 framework.
package com.android.fmradio;
import java.lang.reflect.*;
import java.util.Arrays;
import org.lineageos.kylefm.IKyleFm;
public class ChannelTest {
 public static void main(String[] args) throws Exception {
    FmNative radio = new FmNative(null);
    Field f = FmNative.class.getDeclaredField("radio");
    f.setAccessible(true);
    int[] n = {0};
    f.set(radio, Proxy.newProxyInstance(IKyleFm.class.getClassLoader(),
        new Class[]{IKyleFm.class}, (proxy,m,a) -> {
            int khz=(Integer)a[0];
            assert khz>=87500 && khz<=108000 && khz%100==0;
            n[0]++;
            switch(khz) {
                case 87500: case 108000: return 174;
                case 97500: return 172;
                case 97600: return 177;
                case 97700: return 173;
                default: return 166;
            }
        }));
    assert Arrays.equals(radio.autoScan(),new short[]{875,976,1080}) && n[0]==206;
    assert radio.seek(108f,true)==87.5f;
    assert radio.seek(87.5f,false)==108f;
    assert radio.tune(97.6f) && !radio.tune(108.1f);
    System.out.println("channel tests passed");
 }
}
