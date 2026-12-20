package org.diasurgical.devilutionx;

import android.content.ContentProvider;
import android.content.ContentValues;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;

import java.io.File;
import java.io.FileNotFoundException;
import java.io.IOException;

// Non-exported, read-only provider. Explicit URI grants permit recipients
// to read just one generated report snapshot, not the game or save files.
public final class QaReportProvider extends ContentProvider {
    @Override public boolean onCreate() { return true; }

    private File report(Uri uri) throws FileNotFoundException {
        if (getContext() == null || !("content".equals(uri.getScheme()))
                || !(getContext().getPackageName() + ".qareports").equals(uri.getAuthority())
                || uri.getPathSegments().size() != 1)
            throw new FileNotFoundException("Invalid report URI");
        String name = uri.getLastPathSegment();
        if (!ExportIdentity.isReportSnapshotName(getContext().getPackageName(), name))
            throw new FileNotFoundException("Invalid report name");
        try {
            File dir = new File(getContext().getCacheDir(), "qa-report-share").getCanonicalFile();
            File file = new File(dir, name).getCanonicalFile();
            if (!dir.equals(file.getParentFile()) || !file.isFile())
                throw new FileNotFoundException("Report missing");
            return file;
        } catch (IOException error) {
            throw new FileNotFoundException("Report unavailable");
        }
    }

    @Override public ParcelFileDescriptor openFile(Uri uri, String mode) throws FileNotFoundException {
        if (!"r".equals(mode)) throw new FileNotFoundException("Read only");
        return ParcelFileDescriptor.open(report(uri), ParcelFileDescriptor.MODE_READ_ONLY);
    }

    @Override public String getType(Uri uri) { return "text/plain"; }

    @Override public Cursor query(Uri uri, String[] projection, String selection,
                                  String[] selectionArgs, String sortOrder) {
        try {
            File file = report(uri);
            String[] columns = projection != null ? projection
                    : new String[]{OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE};
            MatrixCursor cursor = new MatrixCursor(columns, 1);
            Object[] row = new Object[columns.length];
            for (int i = 0; i < columns.length; ++i) {
                if (OpenableColumns.DISPLAY_NAME.equals(columns[i])) row[i] = file.getName();
                else if (OpenableColumns.SIZE.equals(columns[i])) row[i] = file.length();
            }
            cursor.addRow(row);
            return cursor;
        } catch (FileNotFoundException error) {
            return null;
        }
    }

    @Override public Uri insert(Uri uri, ContentValues values) { throw new UnsupportedOperationException(); }
    @Override public int update(Uri uri, ContentValues values, String selection, String[] args) { throw new UnsupportedOperationException(); }
    @Override public int delete(Uri uri, String selection, String[] args) { throw new UnsupportedOperationException(); }
}
