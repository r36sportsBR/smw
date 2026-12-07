package br.r36sports.smw;
import android.os.Bundle;
import android.view.View;
import android.util.Log;
import org.libsdl.app.SDLActivity;
import java.io.*;
public class GameActivity extends SDLActivity {
    @Override protected String[] getLibraries(){ return new String[]{"SDL2","main"}; }
    @Override protected void onCreate(Bundle state){
        File root=getExternalFilesDir(null);
        if(root!=null){
            File cfg=new File(root,"smw.ini");
            if(!cfg.exists()) try(InputStream in=getAssets().open("smw.ini");OutputStream out=new FileOutputStream(cfg)){
                byte[] b=new byte[4096];int n;while((n=in.read(b))!=-1)out.write(b,0,n);
            }catch(IOException e){Log.e("SMW","Config copy",e);}
        }
        super.onCreate(state); immersive();
    }
    private void immersive(){getWindow().getDecorView().setSystemUiVisibility(5894|View.SYSTEM_UI_FLAG_LAYOUT_STABLE);}
    @Override public void onWindowFocusChanged(boolean focus){super.onWindowFocusChanged(focus);if(focus)immersive();}
}
