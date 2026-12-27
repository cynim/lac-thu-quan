package vn.lacthuquan.editor;

import android.Manifest;
import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.ContentValues;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.database.Cursor;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.DocumentsContract;
import android.provider.MediaStore;
import android.provider.OpenableColumns;
import android.util.Base64;
import android.view.WindowManager;
import android.webkit.JavascriptInterface;
import android.webkit.ValueCallback;
import android.webkit.WebChromeClient;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import org.json.JSONArray;
import org.json.JSONObject;

/** Vỏ Android của Lạc Thư Quán Editor: hiện trang trong assets, chọn file hoặc cả thư mục sách,
 *  nhận file chia sẻ, ghi file mới vào Download/Lạc Thư Quán hoặc thư mục người dùng chọn, xoá file gốc khi được yêu cầu. */
public class MainActivity extends Activity {
    private static final String FOLDER = "Lạc Thư Quán";
    private static final int PICK_TREE = 3;
    private String treePurpose = "";
    private static final int PICK = 1;
    private WebView web;
    private ValueCallback<Uri[]> picking;
    private final List<Uri> incoming = new ArrayList<Uri>();

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        if (state == null) take(getIntent());
        web = new WebView(this);
        setContentView(web);
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setTextZoom(100);
        web.addJavascriptInterface(new Bridge(), "DonEpub");
        web.setWebViewClient(new WebViewClient() {
            @Override public boolean shouldOverrideUrlLoading(WebView v, String url) { return true; }
        });
        web.setWebChromeClient(new WebChromeClient() {
            @Override public boolean onShowFileChooser(WebView v, ValueCallback<Uri[]> cb, FileChooserParams p) {
                if (picking != null) picking.onReceiveValue(null);
                picking = cb;
                // Không lọc theo loại: nhiều app quản lý file không nhận ra .epub và làm mờ file đi.
                Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE)
                    .setType("*/*").putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);
                try { startActivityForResult(i, PICK); }
                catch (ActivityNotFoundException e) { picking = null; cb.onReceiveValue(null); }
                return true;
            }
        });
        web.loadUrl("file:///android_asset/index.html");
    }

    @Override protected void onActivityResult(int code, int result, Intent data) {
        if (code == PICK_TREE) {
            String uri = "", name = "";
            if (result == RESULT_OK && data != null && data.getData() != null) {
                Uri t = data.getData();
                try {
                    getContentResolver().takePersistableUriPermission(t, Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_WRITE_URI_PERMISSION);
                    uri = t.toString(); name = docName(DocumentsContract.buildDocumentUriUsingTree(t, DocumentsContract.getTreeDocumentId(t)));
                } catch (Exception e) { uri = ""; }
            }
            web.evaluateJavascript("window.thuMuc&&thuMuc(" + JSONObject.quote(treePurpose) + "," + JSONObject.quote(uri) + "," + JSONObject.quote(name) + ")", null);
            return;
        }
        if (code != PICK || picking == null) return;
        List<Uri> out = new ArrayList<Uri>();
        if (result == RESULT_OK && data != null) {
            ClipData c = data.getClipData();
            if (c != null) for (int i = 0; i < c.getItemCount(); i++) out.add(c.getItemAt(i).getUri());
            else if (data.getData() != null) out.add(data.getData());
        }
        picking.onReceiveValue(out.isEmpty() ? null : out.toArray(new Uri[0]));
        picking = null;
    }

    @Override protected void onNewIntent(Intent i) {
        super.onNewIntent(i);
        if (take(i)) web.evaluateJavascript("window.nhanSach&&nhanSach()", null);
    }

    /** Lấy sách từ "Mở bằng" hoặc "Chia sẻ". Chỉ nhận content:// để app khác không trỏ được vào file riêng của app này. */
    private boolean take(Intent i) {
        if (i == null || i.getAction() == null) return false;
        List<Uri> got = new ArrayList<Uri>();
        if (Intent.ACTION_VIEW.equals(i.getAction())) got.add(i.getData());
        else if (Intent.ACTION_SEND.equals(i.getAction())) got.add((Uri) i.getParcelableExtra(Intent.EXTRA_STREAM));
        else if (Intent.ACTION_SEND_MULTIPLE.equals(i.getAction())) {
            ArrayList<Uri> l = i.getParcelableArrayListExtra(Intent.EXTRA_STREAM);
            if (l != null) got.addAll(l);
        }
        boolean any = false;
        synchronized (incoming) {
            for (Uri u : got) if (u != null && "content".equals(u.getScheme())) { incoming.add(u); any = true; }
        }
        return any;
    }

    // Nút Back chỉ thu app xuống, để không mất danh sách sách đang sửa.
    @Override public void onBackPressed() { moveTaskToBack(true); }

    private String nameOf(Uri u) {
        String n = null;
        try {
            Cursor c = getContentResolver().query(u, new String[] {OpenableColumns.DISPLAY_NAME}, null, null, null);
            if (c != null) { if (c.moveToFirst()) n = c.getString(0); c.close(); }
        } catch (Exception e) { /* dùng tên dự phòng */ }
        return n == null ? "sach.epub" : n;
    }

    private String docName(Uri u) {
        String n = "";
        try {
            Cursor c = getContentResolver().query(u, new String[] {DocumentsContract.Document.COLUMN_DISPLAY_NAME}, null, null, null);
            if (c != null) { if (c.moveToFirst()) n = c.getString(0); c.close(); }
        } catch (Exception e) { /* không đọc được tên */ }
        return n == null ? "" : n;
    }

    private static boolean isBook(String n) {
        String l = n.toLowerCase();
        return l.endsWith(".epub") || l.endsWith(".txt") || l.endsWith(".mobi") || l.endsWith(".prc") || l.endsWith(".azw3") || l.endsWith(".azw") || l.endsWith(".pdb");
    }

    /** Liệt kê sách trong thư mục đã cấp quyền, đi sâu tối đa 4 cấp, tối đa 5.000 file. */
    private void walk(Uri tree, String docId, String path, int depth, JSONArray out) throws Exception {
        if (depth > 4 || out.length() >= 5000) return;
        Uri kids = DocumentsContract.buildChildDocumentsUriUsingTree(tree, docId);
        Cursor c = getContentResolver().query(kids, new String[] {DocumentsContract.Document.COLUMN_DOCUMENT_ID, DocumentsContract.Document.COLUMN_DISPLAY_NAME,
            DocumentsContract.Document.COLUMN_MIME_TYPE, DocumentsContract.Document.COLUMN_SIZE}, null, null, null);
        if (c == null) return;
        List<String[]> dirs = new ArrayList<String[]>();
        try {
            while (c.moveToNext() && out.length() < 5000) {
                String id = c.getString(0), name = c.getString(1), mime = c.getString(2);
                if (name == null) continue;
                if (DocumentsContract.Document.MIME_TYPE_DIR.equals(mime)) { if (!name.startsWith(".")) dirs.add(new String[] {id, name}); continue; }
                if (!isBook(name)) continue;
                out.put(new JSONObject().put("doc", DocumentsContract.buildDocumentUriUsingTree(tree, id).toString())
                    .put("parent", DocumentsContract.buildDocumentUriUsingTree(tree, docId).toString())
                    .put("name", name).put("path", path).put("size", c.isNull(3) ? -1 : c.getLong(3)));
            }
        } finally { c.close(); }
        for (String[] d : dirs) walk(tree, d[0], path.isEmpty() ? d[1] : path + "/" + d[1], depth + 1, out);
    }

    private final class Out { Uri uri; File file; String mime; OutputStream stream; boolean saf; }

    private final class Bridge {
        private final HashMap<Integer, Out> outs = new HashMap<Integer, Out>();
        private final HashMap<Integer, InputStream> ins = new HashMap<Integer, InputStream>();
        private int next = 1, seen = 0;
        private final java.util.HashSet<Integer> docs = new java.util.HashSet<Integer>();
        private String error = "";

        @JavascriptInterface public synchronized String inbox() {
            JSONArray a = new JSONArray();
            synchronized (incoming) {
                for (; seen < incoming.size(); seen++) {
                    if (docs.contains(seen)) continue;
                    try { a.put(new JSONObject().put("i", seen).put("name", nameOf(incoming.get(seen)))); } catch (Exception e) { /* bỏ qua */ }
                }
            }
            return a.toString();
        }

        /** Đọc tuần tự; trả chuỗi rỗng khi hết file. */
        @JavascriptInterface public synchronized String read(int i, int off) {
            try {
                InputStream in = ins.get(i);
                if (in == null) { in = getContentResolver().openInputStream(incoming.get(i)); ins.put(i, in); }
                byte[] b = new byte[393216];
                int n = 0, r;
                while (n < b.length && (r = in.read(b, n, b.length - n)) > 0) n += r;
                return n == 0 ? "" : Base64.encodeToString(b, 0, n, Base64.NO_WRAP);
            } catch (Exception e) { error = String.valueOf(e.getMessage()); return ""; }
        }

        @JavascriptInterface public synchronized void done(int i) {
            InputStream in = ins.remove(i);
            try { if (in != null) in.close(); } catch (Exception e) { /* đã đọc xong */ }
        }

        /** Mở hộp chọn thư mục. Kết quả gọi lại window.thuMuc(mucDich, uri, ten). */
        @JavascriptInterface public void pickFolder(final String purpose) {
            runOnUiThread(new Runnable() { @Override public void run() {
                treePurpose = purpose == null ? "" : purpose;
                Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_WRITE_URI_PERMISSION
                    | Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION | Intent.FLAG_GRANT_PREFIX_URI_PERMISSION);
                try { startActivityForResult(i, PICK_TREE); }
                catch (ActivityNotFoundException e) { web.evaluateJavascript("window.thuMuc&&thuMuc(" + JSONObject.quote(treePurpose) + ",\"\",\"\")", null); }
            } });
        }

        /** Tên thư mục đã cấp quyền; chuỗi rỗng nếu quyền đã mất. */
        @JavascriptInterface public String folderName(String tree) {
            try {
                Uri t = Uri.parse(tree);
                boolean ok = false;
                for (android.content.UriPermission p : getContentResolver().getPersistedUriPermissions()) if (p.getUri().equals(t) && p.isWritePermission()) ok = true;
                return ok ? docName(DocumentsContract.buildDocumentUriUsingTree(t, DocumentsContract.getTreeDocumentId(t))) : "";
            } catch (Exception e) { return ""; }
        }

        /** Danh sách sách trong thư mục: JSON [{doc, parent, name, path, size}]. */
        @JavascriptInterface public String list(String tree) {
            JSONArray a = new JSONArray();
            try { Uri t = Uri.parse(tree); walk(t, DocumentsContract.getTreeDocumentId(t), "", 0, a); }
            catch (Exception e) { error = String.valueOf(e.getMessage()); }
            return a.toString();
        }

        /** Đưa một file trong thư mục vào hàng đọc; trả số thứ tự để dùng với read(). */
        @JavascriptInterface public int addDoc(String uri) {
            synchronized (incoming) { incoming.add(Uri.parse(uri)); docs.add(incoming.size() - 1); return incoming.size() - 1; }
        }

        @JavascriptInterface public boolean deleteDoc(String uri) {
            try { return DocumentsContract.deleteDocument(getContentResolver(), Uri.parse(uri)); }
            catch (Exception e) { error = String.valueOf(e.getMessage()); return false; }
        }

        @JavascriptInterface public String rename(String uri, String name) {
            try { Uri u = DocumentsContract.renameDocument(getContentResolver(), Uri.parse(uri), safeName(name)); return u == null ? uri : u.toString(); }
            catch (Exception e) { error = String.valueOf(e.getMessage()); return ""; }
        }

        /** Tạo file mới trong thư mục đã cấp quyền. parent rỗng = thư mục gốc đã chọn. */
        @JavascriptInterface public synchronized int beginIn(String tree, String parent, String name, String mime) {
            try {
                Uri t = Uri.parse(tree);
                Uri dir = parent == null || parent.isEmpty() ? DocumentsContract.buildDocumentUriUsingTree(t, DocumentsContract.getTreeDocumentId(t)) : Uri.parse(parent);
                Out o = new Out();
                o.mime = mime; o.saf = true;
                o.uri = DocumentsContract.createDocument(getContentResolver(), dir, mime, safeName(name));
                if (o.uri == null) throw new Exception("không tạo được file trong thư mục đã chọn");
                o.stream = getContentResolver().openOutputStream(o.uri, "w");
                outs.put(next, o);
                return next++;
            } catch (Exception e) { error = String.valueOf(e.getMessage()); return -1; }
        }

        /** Tên thật của file vừa tạo (Android có thể thêm " (1)" khi trùng tên). */
        @JavascriptInterface public String nameOfDoc(String uri) { return docName(Uri.parse(uri)); }

        private String safeName(String name) {
            String safe = name.replaceAll("[\\\\/:*?\"<>|\\p{Cntrl}]", "").trim();
            if (safe.isEmpty() || safe.startsWith(".")) safe = "sach" + safe;
            if (safe.length() > 110) { int d = safe.lastIndexOf('.'); String x = d > 0 ? safe.substring(d) : ""; safe = safe.substring(0, 100).trim() + x; }
            return safe;
        }

        @JavascriptInterface public synchronized int begin(String name, String mime) {
            try {
                String safe = safeName(name);
                Out o = new Out();
                o.mime = mime;
                if (Build.VERSION.SDK_INT >= 29) {
                    ContentValues v = new ContentValues();
                    v.put("_display_name", safe);
                    v.put("mime_type", mime);
                    v.put("relative_path", "Download/" + FOLDER);
                    v.put("is_pending", 1);
                    o.uri = getContentResolver().insert(Uri.parse("content://media/external/downloads"), v);
                    if (o.uri == null) throw new Exception("Android từ chối tạo file");
                    o.stream = getContentResolver().openOutputStream(o.uri);
                } else {
                    if (checkSelfPermission(Manifest.permission.WRITE_EXTERNAL_STORAGE) != PackageManager.PERMISSION_GRANTED) {
                        requestPermissions(new String[] {Manifest.permission.WRITE_EXTERNAL_STORAGE}, 2);
                        throw new Exception("cho phép app lưu file rồi bấm lại");
                    }
                    File dir = new File(Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOWNLOADS), FOLDER);
                    if (!dir.isDirectory() && !dir.mkdirs()) throw new Exception("không tạo được thư mục");
                    int d = safe.lastIndexOf('.');
                    String a = d > 0 ? safe.substring(0, d) : safe, x = d > 0 ? safe.substring(d) : "";
                    File f = new File(dir, safe);
                    for (int k = 1; f.exists(); k++) f = new File(dir, a + " (" + k + ")" + x);
                    o.file = f;
                    o.stream = new FileOutputStream(f);
                }
                outs.put(next, o);
                return next++;
            } catch (Exception e) { error = String.valueOf(e.getMessage()); return -1; }
        }

        @JavascriptInterface public synchronized boolean write(int id, String b64) {
            Out o = outs.get(id);
            try { o.stream.write(Base64.decode(b64, Base64.NO_WRAP)); return true; }
            catch (Exception e) {
                error = String.valueOf(e.getMessage());
                outs.remove(id);
                // Không để lại file dở dang.
                try { if (o != null) { o.stream.close(); if (o.saf) DocumentsContract.deleteDocument(getContentResolver(), o.uri); else if (o.uri != null) getContentResolver().delete(o.uri, null, null); else o.file.delete(); } } catch (Exception x) { /* hết cách */ }
                return false;
            }
        }

        @JavascriptInterface public synchronized String finish(int id) {
            Out o = outs.remove(id);
            try {
                o.stream.close();
                if (o.saf) return o.uri.toString();
                if (o.uri != null) {
                    ContentValues v = new ContentValues();
                    v.put("is_pending", 0);
                    getContentResolver().update(o.uri, v, null, null);
                } else {
                    ContentValues v = new ContentValues();
                    v.put("_data", o.file.getAbsolutePath());
                    v.put("mime_type", o.mime);
                    Uri u = getContentResolver().insert(MediaStore.Files.getContentUri("external"), v);
                    o.uri = u != null ? u : Uri.fromFile(o.file);
                }
                return o.uri.toString();
            } catch (Exception e) { error = String.valueOf(e.getMessage()); return ""; }
        }

        @JavascriptInterface public synchronized String lastError() { return error; }

        @JavascriptInterface public boolean open(String uri) {
            Uri u = Uri.parse(uri);
            if (!"content".equals(u.getScheme())) return false;
            try {
                Intent i = new Intent(Intent.ACTION_VIEW).setDataAndType(u, "application/epub+zip").addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
                startActivity(Intent.createChooser(i, "Mở sách bằng"));
                return true;
            } catch (Exception e) { return false; }
        }

        @JavascriptInterface public void copy(final String text) {
            runOnUiThread(new Runnable() { @Override public void run() {
                ((ClipboardManager) getSystemService(Context.CLIPBOARD_SERVICE)).setPrimaryClip(ClipData.newPlainText("Báo cáo", text));
            } });
        }

        @JavascriptInterface public void awake(final boolean on) {
            runOnUiThread(new Runnable() { @Override public void run() {
                if (on) getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                else getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
            } });
        }
    }
}
