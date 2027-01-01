package tr.com.talaos.mobil;

import android.content.*;
import android.database.*;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;
import android.webkit.MimeTypeMap;
import java.io.*;

/** TALA HD'deki bir dosyayı, kullanıcı paylaşınca, yalnızca seçilen uygulamaya okutur. */
public final class Saglayici extends ContentProvider {
    static Uri uri(File f) { return new Uri.Builder().scheme("content").authority("tr.com.talaos.mobil.dosya").path(f.getPath().substring(Dosya.kok.getPath().length())).build(); }
    static String tur(File f) { String t = MimeTypeMap.getSingleton().getMimeTypeFromExtension(Dosya.uzanti(f)); return t == null ? "application/octet-stream" : t; }
    private static File dosya(Uri u) throws FileNotFoundException {
        try {
            File f = new File(Dosya.kok, u.getPath()).getCanonicalFile();
            if (f.getPath().startsWith(Dosya.kok.getCanonicalPath() + "/") && f.isFile()) return f;
        } catch (IOException ignored) { }
        throw new FileNotFoundException();
    }
    @Override public boolean onCreate() { return true; }
    @Override public String getType(Uri u) { try { return tur(dosya(u)); } catch (FileNotFoundException e) { return null; } }
    @Override public ParcelFileDescriptor openFile(Uri u, String kip) throws FileNotFoundException {
        if (!"r".equals(kip)) throw new SecurityException("yalnızca okunur");
        return ParcelFileDescriptor.open(dosya(u), ParcelFileDescriptor.MODE_READ_ONLY);
    }
    @Override public Cursor query(Uri u, String[] p, String s, String[] a, String o) {
        try {
            File f = dosya(u);
            MatrixCursor c = new MatrixCursor(new String[]{OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE});
            c.addRow(new Object[]{f.getName(), f.length()});
            return c;
        } catch (FileNotFoundException e) { return null; }
    }
    @Override public Uri insert(Uri u, ContentValues v) { return null; }
    @Override public int delete(Uri u, String s, String[] a) { return 0; }
    @Override public int update(Uri u, ContentValues v, String s, String[] a) { return 0; }
}
