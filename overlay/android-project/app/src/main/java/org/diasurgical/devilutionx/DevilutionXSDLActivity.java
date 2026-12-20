package org.diasurgical.devilutionx;

import android.app.ActivityManager;
import android.app.AlertDialog;
import android.app.ApplicationExitInfo;
import android.content.ClipData;
import android.content.ContentValues;
import android.content.ClipboardManager;
import android.content.Intent;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Insets;
import android.graphics.Rect;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.MediaStore;
import android.provider.DocumentsContract;
import android.provider.OpenableColumns;
import android.database.Cursor;
import android.net.Uri;
import android.widget.Toast;
import android.util.DisplayMetrics;
import android.view.SurfaceHolder;
import android.view.Surface;
import android.view.View;
import android.view.ViewGroup;
import android.view.SurfaceView;
import android.view.ViewTreeObserver;
import android.view.WindowInsets;
import android.view.WindowManager;

import org.libsdl.app.SDLActivity;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.security.MessageDigest;
import java.io.OutputStream;
import java.util.UUID;
import java.util.Arrays;
import java.util.Comparator;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;
import java.util.concurrent.atomic.AtomicBoolean;
import java.text.DateFormat;
import java.util.Date;
import java.util.List;
import java.util.Locale;

public class DevilutionXSDLActivity extends SDLActivity {
	private ExternalFilesManager fileManager;
	private boolean noExit;
	private boolean startupDiagnosticsShown;
    private static final int QA_SAVE_REQUEST = 0x5141;
    private static final int MODEL_IMPORT_REQUEST = 0x5142;
    private static final int ACTOR_IMPORT_REQUEST = 0x5143;
    private static final long MODEL_MAX_BYTES = 16L * 1024 * 1024;
    private final AtomicBoolean modelImportBusy = new AtomicBoolean(false);

    public String worldEditorModelDirectory() {
        File dir = new File(getFilesDir(), "world-model-inbox");
        if (!dir.isDirectory() && !dir.mkdirs()) return "";
        return dir.getAbsolutePath();
    }

    // SAF picker: no MANAGE_EXTERNAL_STORAGE and no assumption that the
    // app can enumerate shared Downloads on recent Android versions.
    public void worldEditorImportModels() { openModelPicker(false); }
    public void actorWorkshopImportInputs() { openModelPicker(true); }
    private void openModelPicker(boolean actorInput) {
        runOnUiThread(() -> {
            if (modelImportBusy.get()) { qaExportToast("Model import already running"); return; }
            Intent pick = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            pick.addCategory(Intent.CATEGORY_OPENABLE);
            pick.setType("*/*");
            pick.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);
            pick.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            if (Build.VERSION.SDK_INT >= 26) {
                pick.putExtra(DocumentsContract.EXTRA_INITIAL_URI,
                    DocumentsContract.buildDocumentUri("com.android.externalstorage.documents", actorInput ? "primary:Download/Models/Actors" : "primary:Download/Models"));
            }
            try { startActivityForResult(pick, actorInput ? ACTOR_IMPORT_REQUEST : MODEL_IMPORT_REQUEST); }
            catch (RuntimeException error) { qaExportToast("Cannot open model file picker"); }
        });
    }

    private boolean stageModel(Uri uri, boolean actorInput) throws Exception {
        String ext = actorInput ? ".awactor" : ".glb";
        String name = "model" + ext;
        try (Cursor cursor = getContentResolver().query(uri, new String[]{OpenableColumns.DISPLAY_NAME}, null, null, null)) {
            if (cursor != null && cursor.moveToFirst() && !cursor.isNull(0)) name = cursor.getString(0);
        }
        if (!name.toLowerCase(Locale.ROOT).endsWith(ext)) return false;
        String folder = worldEditorModelDirectory();
        if (folder.isEmpty()) return false;
        File dir = new File(folder);
        File[] staged = dir.listFiles((d,n) -> n.endsWith(ext));
        if (staged == null || staged.length >= 128) return false;
        name = name.replaceAll("[^A-Za-z0-9._ -]", "_");
        name = name.substring(0,name.length()-ext.length()) + ext;
        if (name.length() > 60) name = name.substring(0, 60-ext.length()) + ext;
        File temp = File.createTempFile("model-", ".tmp", dir);
        try {
            MessageDigest digest = MessageDigest.getInstance("SHA-256");
            long total = 0;
            try (InputStream in = getContentResolver().openInputStream(uri);
                 FileOutputStream out = new FileOutputStream(temp)) {
                if (in == null) return false;
                byte[] buf = new byte[65536];
                int n;
                while ((n = in.read(buf)) != -1) {
                    if (n == 0) continue;
                    total += n;
                    if (total > (actorInput ? 16384 : MODEL_MAX_BYTES)) return false;
                    digest.update(buf,0,n); out.write(buf,0,n);
                }
            }
            if (total < 20) return false;
            try (FileInputStream in = new FileInputStream(temp)) {
                if (actorInput) {
                    for (byte b : "AWINPUT1\n".getBytes(java.nio.charset.StandardCharsets.US_ASCII))
                        if (in.read() != (b & 255)) return false;
                } else if (in.read()!='g' || in.read()!='l' || in.read()!='T' || in.read()!='F') return false;
            }
            StringBuilder id = new StringBuilder();
            for (byte b : digest.digest()) id.append(String.format(Locale.ROOT,"%02x",b & 255));
            String prefix = id.toString() + "_";
            for (File file : staged) if (file.getName().startsWith(prefix)) return true;
            return temp.renameTo(new File(dir, prefix + name));
        } finally { if (temp.exists()) temp.delete(); }
    }

    private void receiveModels(int resultCode, Intent data, boolean actorInput) {
        if (resultCode != RESULT_OK || data == null || !modelImportBusy.compareAndSet(false,true)) return;
        new Thread(() -> {
            int ok=0, failed=0;
            try {
                ClipData clips=data.getClipData();
                if (clips != null) {
                    for (int i=0;i<Math.min(32,clips.getItemCount());++i) {
                        try { if (stageModel(clips.getItemAt(i).getUri(),actorInput)) ++ok; else ++failed; }
                        catch (Exception error) { ++failed; android.util.Log.w("ModelImport","Model rejected",error); }
                    }
                    failed += Math.max(0,clips.getItemCount()-32);
                } else if (data.getData() != null) {
                    try { if (stageModel(data.getData(),actorInput)) ++ok; else ++failed; }
                    catch (Exception error) { ++failed; }
                }
            } finally { modelImportBusy.set(false); }
            qaExportToast("Selected "+ok+(actorInput?" actor inputs, ":" GLB, ")+failed+" rejected. Tap REFRESH.");
        }, "world-model-import").start();
    }
    public int geometryLabPressure() {
        ActivityManager manager=(ActivityManager)getSystemService(ACTIVITY_SERVICE);
        if (manager != null) {
            ActivityManager.MemoryInfo info=new ActivityManager.MemoryInfo();
            manager.getMemoryInfo(info);
            if (info.lowMemory || info.availMem<192L*1024*1024) return 7;
        }
        if (Build.VERSION.SDK_INT>=29) {
            android.os.PowerManager pm=(android.os.PowerManager)getSystemService(POWER_SERVICE);
            if (pm!=null) return pm.getCurrentThermalStatus();
        }
        return -1;
    }
    private String pendingQaReport;
    private final AtomicBoolean screenshotSaving = new AtomicBoolean(false);
    private final AtomicBoolean qaBundleSaving = new AtomicBoolean(false);
    // Vulkan owns this separate surface, never the existing SDL/EGL producer.
    // It does not consume touch; the original SDL surface remains underneath.
    // Only the editor needs this horizontal safe area. Keep the Vulkan
    // surface edge-to-edge; expose display-relative fractions to native UI.
    private volatile int editorSafeInsets;
    public int worldEditorSafeInsets() { return editorSafeInsets; }

    private void updateEditorSafeInsets() {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.P) return;
        View decor=getWindow().getDecorView();
        WindowInsets insets=decor.getRootWindowInsets();
        if (insets==null || decor.getWidth()<=0) return;
        android.view.DisplayCutout cutout=insets.getDisplayCutout();
        if (cutout==null) { editorSafeInsets=0; return; }
        int width=decor.getWidth();
        int left=(int)Math.min(10000L,((long)cutout.getSafeInsetLeft()*10000+width-1)/width);
        int right=(int)Math.min(10000L,((long)cutout.getSafeInsetRight()*10000+width-1)/width);
        editorSafeInsets=(left<<16)|right;
    }

    private volatile boolean directVulkanWanted;
    private volatile boolean directVulkanResumed;
    private volatile Surface directVulkanSurface;
    private SurfaceView directVulkanView;
    private volatile boolean recoverVulkanCrash;
    private boolean vulkanSessionMarked;
    private int vulkanRecoveryChoice;
    private AlertDialog vulkanRecoveryDialog;

    // Only the Android OS's recorded crash result qualifies for recovery.
    // Ordinary exit, backgrounding, driver error returns and force-stop do not.
    private void checkVulkanCrashRecovery() {
        SharedPreferences prefs=getSharedPreferences("vulkan_session", MODE_PRIVATE);
        long started=prefs.getLong("started", 0);
        if (started>0 && Build.VERSION.SDK_INT>=Build.VERSION_CODES.R) {
            try {
                ActivityManager manager=getSystemService(ActivityManager.class);
                if (manager!=null) {
                    List<ApplicationExitInfo> exits=manager.getHistoricalProcessExitReasons(getPackageName(),0,1);
                    if (!exits.isEmpty()) {
                        ApplicationExitInfo exit=exits.get(0);
                        recoverVulkanCrash=exit.getTimestamp()>=started &&
                            (exit.getReason()==ApplicationExitInfo.REASON_CRASH_NATIVE ||
                             exit.getReason()==ApplicationExitInfo.REASON_CRASH);
                    }
                }
            } catch (RuntimeException error) {
                android.util.Log.w("VulkanOutput","Could not check previous exit",error);
            }
        }
        // Consume previous-session evidence once; a new request starts a new session.
        prefs.edit().remove("started").commit();
    }

    // This is a user choice, never an automatic downgrade after an API error.
    public void offerVulkanRecoveryChoice() {
        runOnUiThread(() -> {
            if (isFinishing() || isDestroyed() || !directVulkanResumed || vulkanRecoveryDialog!=null) {
                synchronized (this) { vulkanRecoveryChoice=2; }
                return;
            }
            AlertDialog dialog=new AlertDialog.Builder(this)
                .setTitle("Vulkan output is waiting")
                .setMessage("Keep retrying Vulkan or manually switch to the CPU renderer?")
                .setPositiveButton("Keep Vulkan", (d,b) -> {
                    synchronized (this) { vulkanRecoveryChoice=2; }
                })
                .setNegativeButton("Switch to CPU", (d,b) -> {
                    synchronized (this) { vulkanRecoveryChoice=1; }
                })
                .setOnCancelListener(d -> {
                    synchronized (this) { vulkanRecoveryChoice=2; }
                }).create();
            vulkanRecoveryDialog=dialog;
            dialog.setOnDismissListener(d -> {
                vulkanRecoveryDialog=null;
                synchronized (this) {
                    if (vulkanRecoveryChoice==0) vulkanRecoveryChoice=2;
                }
            });
            dialog.show();
        });
    }

    public synchronized int consumeVulkanRecoveryChoice() {
        int choice=vulkanRecoveryChoice;
        vulkanRecoveryChoice=0;
        return choice;
    }

    public synchronized boolean consumeVulkanCrashRecovery() {
        boolean recover=recoverVulkanCrash;
        recoverVulkanCrash=false;
        return recover;
    }

    public synchronized void markVulkanSession(boolean wanted) {
        if (vulkanSessionMarked==wanted) return;
        SharedPreferences.Editor editor=getSharedPreferences("vulkan_session", MODE_PRIVATE).edit();
        if (wanted) editor.putLong("started",System.currentTimeMillis());
        else editor.remove("started");
        editor.commit();
        vulkanSessionMarked=wanted;
    }

    private void updateVulkanVisibility() {
        if (directVulkanView==null) return;
        boolean show=directVulkanWanted&&directVulkanResumed;
        int visibility=show?View.VISIBLE:View.INVISIBLE;
        if (directVulkanView.getVisibility()!=visibility)
            directVulkanView.setVisibility(visibility);
        if (show) {
            Surface surface=directVulkanView.getHolder().getSurface();
            if (surface!=null&&surface.isValid()) directVulkanSurface=surface;
        }
    }

    public void requestVulkanSurface(boolean wanted) {
        directVulkanWanted=wanted;
        // A temporary surface suspension must not change the renderer's
        // persisted crash-recovery marker.
        if (wanted) markVulkanSession(true);
        runOnUiThread(this::updateVulkanVisibility);
    }

    public Surface getVulkanSurface() {
        Surface surface = directVulkanSurface;
        return directVulkanWanted && directVulkanResumed && surface != null && surface.isValid() ? surface : null;
    }

    private void initializeVulkanSurface() {
        directVulkanView = new SurfaceView(this);
        directVulkanView.setZOrderMediaOverlay(true);
        directVulkanView.setFocusable(false);
        directVulkanView.setClickable(false);
        directVulkanView.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        directVulkanView.setVisibility(View.INVISIBLE);
        directVulkanView.getHolder().addCallback(new SurfaceHolder.Callback() {
            @Override public void surfaceCreated(SurfaceHolder holder) {
                directVulkanSurface = holder.getSurface();
            }
            @Override public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
                directVulkanSurface = holder.getSurface();
            }
            @Override public void surfaceDestroyed(SurfaceHolder holder) {
                directVulkanSurface = null;
            }
        });
        mLayout.addView(directVulkanView, new ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        updateVulkanVisibility();
    }

    @Override protected void onResume() {
        directVulkanResumed = true;
        super.onResume();
        updateVulkanVisibility();
    }

    @Override protected void onPause() {
        directVulkanResumed = false;
        updateVulkanVisibility();
        super.onPause();
    }

	protected void onCreate(Bundle savedInstanceState) {
		// windowSoftInputMode=adjustPan stopped working
		// for fullscreen apps after Android 7.0
		if (Build.VERSION.SDK_INT >= 25)
			trackVisibleSpace();

		// Force app to overlap with the display cutout
		if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P)
			getWindow().getAttributes().layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS;

		fileManager = new ExternalFilesManager(this);
        if (savedInstanceState != null) {
            pendingQaReport = savedInstanceState.getString("pendingQaReport");
        }

		migrateSaveGames();
        checkVulkanCrashRecovery();

		super.onCreate(savedInstanceState);
        if (mLayout != null) initializeVulkanSurface();
        View decor=getWindow().getDecorView();
        decor.getViewTreeObserver().addOnGlobalLayoutListener(this::updateEditorSafeInsets);
        decor.post(this::updateEditorSafeInsets);
	}

	/**
	 * On app launch make sure the game data is present
	 */
	protected void onStart() {
		super.onStart();

		if (isMissingGameData()) {
			Intent intent = new Intent(this, DataActivity.class);
			startActivity(intent);
			noExit = true;
			this.finish();
			return;
		}

		if (!startupDiagnosticsShown) {
			startupDiagnosticsShown = true;
			if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R && showPreviousCrash())
				return;
			showRecoveredQaReport();
		}
	}

	@android.annotation.TargetApi(Build.VERSION_CODES.R)
	private boolean showPreviousCrash() {
		ActivityManager manager = getSystemService(ActivityManager.class);
		if (manager == null)
			return false;

		List<ApplicationExitInfo> exits = manager.getHistoricalProcessExitReasons(getPackageName(), 0, 1);
		if (exits.isEmpty())
			return false;

		ApplicationExitInfo exit = exits.get(0);
		int reason = exit.getReason();
		if (reason != ApplicationExitInfo.REASON_CRASH_NATIVE && reason != ApplicationExitInfo.REASON_CRASH)
			return false;

		SharedPreferences preferences = getSharedPreferences("crash_diagnostics", MODE_PRIVATE);
		long timestamp = exit.getTimestamp();
		if (timestamp <= preferences.getLong("dismissed_exit", 0))
			return false;

        // Keep only OS exit metadata alongside the bounded previous native report.
        // No stack trace, savegame, or arbitrary app data is copied.
        try {
            File crashFile = new File(fileManager.getExternalFilesDirectory(), "auto-diagnostics-crash.txt");
            try (FileOutputStream stream = new FileOutputStream(crashFile, false)) {
                String metadata = "Previous Android crash: timestamp_ms=" + timestamp
                        + " reason=" + reason + " status=" + exit.getStatus()
                        + " android=" + Build.VERSION.RELEASE + "\n";
                stream.write(metadata.getBytes("UTF-8"));
            }
        } catch (IOException | RuntimeException error) {
            android.util.Log.w("AutoDiagnostics", "Crash metadata write failed", error);
        }
		String description = exit.getDescription();
		String report = "Diablo FPS"
				+ "\nAndroid " + Build.VERSION.RELEASE + " (" + Build.MODEL + ")"
				+ "\n" + DateFormat.getDateTimeInstance().format(new Date(timestamp))
				+ "\n" + (reason == ApplicationExitInfo.REASON_CRASH_NATIVE ? "Native crash" : "Java crash")
				+ "\nStatus: " + exit.getStatus()
				+ (description == null ? "" : "\n" + description);

		AlertDialog crashDialog = new AlertDialog.Builder(this)
				.setTitle("Záznam posledního pádu")
				.setMessage(report)
				.setPositiveButton("Kopírovat", (dialog, button) -> {
					ClipboardManager clipboard = getSystemService(ClipboardManager.class);
					if (clipboard != null)
						clipboard.setPrimaryClip(ClipData.newPlainText("Diablo FPS crash", report));
					preferences.edit().putLong("dismissed_exit", timestamp).apply();
				})
				.setNegativeButton("Zavřít", (dialog, button) ->
						preferences.edit().putLong("dismissed_exit", timestamp).apply())
				.create();
		crashDialog.setOnDismissListener(ignored -> showRecoveredQaReport());
		crashDialog.show();
		return true;
	}

	/**
	 * When the user exits the game, use System.exit(0)
	 * to clear memory and prevent errors on restart
	 */
	protected void onDestroy() {
        requestVulkanSurface(false);
		super.onDestroy();

		if (!noExit) {
			System.exit(0);
		}
	}

	private void trackVisibleSpace() {
		this.getWindow().getDecorView().getViewTreeObserver().addOnGlobalLayoutListener(new ViewTreeObserver.OnGlobalLayoutListener() {
			@Override
			public void onGlobalLayout() {
				SurfaceView surface = mSurface;
				SurfaceHolder holder = surface.getHolder();

				if (!isIMEVisible()) {
					holder.setSizeFromLayout();
					return;
				}

				// Software keyboard may encroach on the app's visible space so
				// force the drawing surface to fit in the visible display frame
				Rect visibleSpace = new Rect();
				getVisibleSpaceAroundIME(visibleSpace);
				holder.setFixedSize(visibleSpace.width(), visibleSpace.height());
			}

			private boolean isIMEVisible() {
				// Window insets are not available before Android 11 so
				// we must always assume the software keyboard is visible
				if (Build.VERSION.SDK_INT < Build.VERSION_CODES.R)
					return true;

				WindowInsets rootInsets = getWindow().getDecorView().getRootWindowInsets();
				return rootInsets.isVisible(WindowInsets.Type.ime());
			}

			private void getVisibleSpaceAroundIME(Rect visibleSpace) {
				if (Build.VERSION.SDK_INT < Build.VERSION_CODES.R) {
					getWindow().getDecorView().getWindowVisibleDisplayFrame(visibleSpace);
					return;
				}

				WindowInsets rootInsets = getWindow().getDecorView().getRootWindowInsets();
				Insets imeInsets = rootInsets.getInsets(WindowInsets.Type.ime());
				DisplayMetrics realMetrics = new DisplayMetrics();
				getDisplay().getRealMetrics(realMetrics);

				visibleSpace.top = imeInsets.top;
				visibleSpace.left = imeInsets.left;
				visibleSpace.right = realMetrics.widthPixels - imeInsets.right;
				visibleSpace.bottom = realMetrics.heightPixels - imeInsets.bottom;
			}
		});
	}

	private boolean isMissingGameData() {
		String lang = Locale.getDefault().toString();
		if (lang.startsWith("pl") && !fileManager.hasFile("pl.mpq"))
			return true;
		if (lang.startsWith("ru") && !fileManager.hasFile("ru.mpq"))
			return true;
		File fonts_mpq = fileManager.getFile("/fonts.mpq");
		if (lang.startsWith("ko") || lang.startsWith("zh") || lang.startsWith("ja") || fonts_mpq.exists()) {
			if (!fonts_mpq.exists() || areFontsOutOfDate(fonts_mpq.getAbsolutePath()))
				return true;
		}

		return !fileManager.hasFile("diabdat.mpq") &&
				!fileManager.hasFile("DIABDAT.MPQ") &&
				!fileManager.hasFile("spawn.mpq");
	}

	private void migrateSaveGames() {
		File[] files = getFilesDir().listFiles();
		if (files == null)
			return;
		for (File internalFile : files) {
			fileManager.migrateFile(internalFile);
		}
	}

	/**
	 * This method is called by SDL using JNI.
	 */
	public String getLocale()
	{
		return Locale.getDefault().toString();
	}

	protected String[] getArguments() {
		String externalDir = fileManager.getExternalFilesDirectory();

		if (BuildConfig.DEBUG) {
			return new String[]{
				"--data-dir",
				externalDir,
				"--config-dir",
				externalDir,
				"--save-dir",
				externalDir,
				"--verbose",
			};
		}

		return new String[]{
			"--data-dir",
			externalDir,
			"--config-dir",
			externalDir,
			"--save-dir",
			externalDir
		};
	}

	protected String[] getLibraries() {
		return new String[]{
				"devilutionx"
		};
	}

    // Read the latest on-disk report once per activity launch, including an
    // incomplete scan. No active scan or save modification is needed.
    private void showRecoveredQaReport() {
        new Thread(() -> {
            try {
                File root = new File(fileManager.getExternalFilesDirectory()).getCanonicalFile();
                File latest = QaReportRecovery.findLatest(root);
                if (latest == null) return;
                String summary = QaReportRecovery.summarize(latest);
                runOnUiThread(() -> {
                    if (isFinishing() || isDestroyed()) return;
                    new AlertDialog.Builder(this)
                            .setTitle("Poslední QA report")
                            .setMessage(summary)
                            .setPositiveButton(new File(latest.getParentFile(), "qa-evidence").isDirectory() ? "SAVE ZIP" : "SAVE TXT", (dialog, button) ->
                                    exportAutoQaReport(latest.getAbsolutePath(), summary, 1))
                            .setNeutralButton("COPY", (dialog, button) ->
                                    exportAutoQaReport(latest.getAbsolutePath(), summary, 0))
                            .setNegativeButton("Pokračovat", null)
                            .show();
                });
            } catch (IOException | RuntimeException error) {
                android.util.Log.e("AutoQA", "Report recovery failed", error);
                runOnUiThread(() -> {
                    if (!isFinishing() && !isDestroyed())
                        Toast.makeText(this, "QA report recovery failed", Toast.LENGTH_LONG).show();
                });
            }
        }, "qa-report-recovery").start();
    }

    private File checkedQaReport(String reportPath) throws IOException {
        File root = new File(fileManager.getExternalFilesDirectory()).getCanonicalFile();
        File source = new File(reportPath).getCanonicalFile();
        File session = source.getParentFile();
        if (root.equals(session) && source.getName().equals("auto-diagnostics-report.txt")
                && source.isFile()) return source;
        if (session == null || !root.equals(session.getParentFile())
                || !session.getName().startsWith("fps-auto-qa-")
                || !source.getName().equals("auto-qa-report.txt") || !source.isFile())
            throw new IOException("Invalid QA report");
        return source;
    }

    private String exportFolderName() {
        return ExportIdentity.folderName(getPackageName());
    }

    private String exportFilePrefix() {
        return ExportIdentity.filePrefix(getPackageName());
    }

    private String exportPath(String directory) {
        return directory + "/" + exportFolderName();
    }

    private String qaReportName(File source) {
        if (source.getName().equals("auto-diagnostics-report.txt"))
            return exportFilePrefix() + "-autodiagnostics-" + System.currentTimeMillis() + ".txt";
        String session = source.getParentFile().getName();
        return exportFilePrefix() + "-qa-" + session.substring("fps-auto-qa-".length()) + ".txt";
    }

    private void copyQaReport(File source, OutputStream out) throws IOException {
        if (out == null) throw new IOException("Cannot open destination");
        try (FileInputStream in = new FileInputStream(source)) {
            byte[] buffer = new byte[32768];
            int count;
            while ((count = in.read(buffer)) != -1) out.write(buffer, 0, count);
        }
    }

    private void qaExportToast(String message) {
        runOnUiThread(() -> {
            if (!isFinishing() && !isDestroyed())
                Toast.makeText(this, message, Toast.LENGTH_LONG).show();
        });
    }

    // Called by native RenderPresent after gamepad composition.
    public void saveInGameScreenshot(int width, int height, int[] pixels) {
        if (width <= 0 || height <= 0 || pixels == null
                || (long) width * height != pixels.length || pixels.length > 12000000) {
            qaExportToast("SHOT: invalid image");
            return;
        }
        if (!screenshotSaving.compareAndSet(false, true)) {
            qaExportToast("SHOT: previous image still saving");
            return;
        }
        try {
            new Thread(() -> {
                Bitmap bitmap = null;
                try {
                    bitmap = Bitmap.createBitmap(pixels, width, height, Bitmap.Config.ARGB_8888);
                    String name = exportFilePrefix() + "-shot-" + System.currentTimeMillis() + "-" + UUID.randomUUID() + ".png";
                    if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
                        saveScreenshotToPictures(bitmap, name);
                        qaExportToast("SHOT saved in " + exportPath(Environment.DIRECTORY_PICTURES));
                    } else {
                        File dir = getExternalFilesDir(Environment.DIRECTORY_PICTURES);
                        if (dir == null) throw new IOException("Pictures storage unavailable");
                        File shots = new File(dir, exportFolderName());
                        if (!shots.isDirectory() && !shots.mkdirs())
                            throw new IOException("Cannot create screenshot directory");
                        File destination = new File(shots, name);
                        boolean written = false;
                        try {
                            try (OutputStream out = new FileOutputStream(destination)) {
                                if (!bitmap.compress(Bitmap.CompressFormat.PNG, 100, out))
                                    throw new IOException("PNG compression failed");
                            }
                            written = true;
                        } finally {
                            if (!written) destination.delete();
                        }
                        qaExportToast("SHOT saved in app " + exportPath(Environment.DIRECTORY_PICTURES));
                    }
                } catch (IOException | RuntimeException | OutOfMemoryError error) {
                    android.util.Log.e("DiabloSHOT", "Screenshot save failed", error);
                    qaExportToast("SHOT save failed");
                } finally {
                    if (bitmap != null) bitmap.recycle();
                    screenshotSaving.set(false);
                }
            }, "diablo-shot-save").start();
        } catch (RuntimeException | OutOfMemoryError error) {
            screenshotSaving.set(false);
            android.util.Log.e("DiabloSHOT", "Cannot start screenshot worker", error);
            qaExportToast("SHOT save failed");
        }
    }

    @android.annotation.TargetApi(Build.VERSION_CODES.Q)
    private void saveScreenshotToPictures(Bitmap bitmap, String name) throws IOException {
        ContentValues values = new ContentValues();
        values.put(MediaStore.MediaColumns.DISPLAY_NAME, name);
        values.put(MediaStore.MediaColumns.MIME_TYPE, "image/png");
        values.put(MediaStore.MediaColumns.RELATIVE_PATH, exportPath(Environment.DIRECTORY_PICTURES));
        values.put(MediaStore.MediaColumns.IS_PENDING, 1);
        Uri destination = getContentResolver().insert(
                MediaStore.Images.Media.getContentUri(MediaStore.VOLUME_EXTERNAL_PRIMARY), values);
        if (destination == null) throw new IOException("Cannot create screenshot");
        boolean published = false;
        try {
            try (OutputStream out = getContentResolver().openOutputStream(destination, "w")) {
                if (out == null || !bitmap.compress(Bitmap.CompressFormat.PNG, 100, out))
                    throw new IOException("PNG compression failed");
            }
            ContentValues ready = new ContentValues();
            ready.put(MediaStore.MediaColumns.IS_PENDING, 0);
            if (getContentResolver().update(destination, ready, null, null) != 1)
                throw new IOException("Cannot publish screenshot");
            published = true;
        } finally {
            if (!published) getContentResolver().delete(destination, null, null);
        }
    }

    @android.annotation.TargetApi(Build.VERSION_CODES.Q)
    private void saveQaToDownloads(File source) throws IOException {
        ContentValues values = new ContentValues();
        values.put(MediaStore.MediaColumns.DISPLAY_NAME, qaReportName(source));
        values.put(MediaStore.MediaColumns.MIME_TYPE, "text/plain");
        values.put(MediaStore.MediaColumns.RELATIVE_PATH, exportPath(Environment.DIRECTORY_DOWNLOADS));
        values.put(MediaStore.MediaColumns.IS_PENDING, 1);
        Uri destination = getContentResolver().insert(
                MediaStore.Downloads.getContentUri(MediaStore.VOLUME_EXTERNAL_PRIMARY), values);
        if (destination == null) throw new IOException("Cannot create download");
        boolean published = false;
        try {
            try (OutputStream out = getContentResolver().openOutputStream(destination, "w")) {
                copyQaReport(source, out);
            }
            ContentValues ready = new ContentValues();
            ready.put(MediaStore.MediaColumns.IS_PENDING, 0);
            if (getContentResolver().update(destination, ready, null, null) != 1)
                throw new IOException("Cannot publish download");
            published = true;
        } finally {
            if (!published) getContentResolver().delete(destination, null, null);
        }
        qaExportToast("QA TXT saved in " + exportPath(Environment.DIRECTORY_DOWNLOADS));
    }

    // Older Android, or a device whose Downloads provider rejected the write:
    // use the system file picker without broad storage permissions.
    private void chooseQaDestination(File source) {
        runOnUiThread(() -> {
            if (isFinishing() || isDestroyed()) return;
            if (pendingQaReport != null) {
                qaExportToast("Finish the current save first");
                return;
            }
            pendingQaReport = source.getAbsolutePath();
            Intent create = new Intent(Intent.ACTION_CREATE_DOCUMENT);
            create.addCategory(Intent.CATEGORY_OPENABLE);
            create.setType("text/plain");
            create.putExtra(Intent.EXTRA_TITLE, qaReportName(source));
            try {
                startActivityForResult(create, QA_SAVE_REQUEST);
            } catch (RuntimeException error) {
                pendingQaReport = null;
                qaExportToast("Cannot open file picker");
            }
        });
    }

    public void onSaveInstanceState(Bundle state) {
        super.onSaveInstanceState(state);
        if (pendingQaReport != null) state.putString("pendingQaReport", pendingQaReport);
    }

    public void onActivityResult(int requestCode, int resultCode, Intent data) {
        if (requestCode == MODEL_IMPORT_REQUEST || requestCode == ACTOR_IMPORT_REQUEST) { receiveModels(resultCode,data,requestCode == ACTOR_IMPORT_REQUEST); return; }
        if (requestCode != QA_SAVE_REQUEST) {
            super.onActivityResult(requestCode, resultCode, data);
            return;
        }
        String reportPath = pendingQaReport;
        pendingQaReport = null;
        if (resultCode != RESULT_OK || data == null || data.getData() == null) return;
        if (reportPath == null) {
            qaExportToast("QA report selection expired; retry SAVE TXT");
            return;
        }
        Uri destination = data.getData();
        new Thread(() -> {
            try {
                File source = checkedQaReport(reportPath);
                try (OutputStream out = getContentResolver().openOutputStream(destination, "w")) {
                    copyQaReport(source, out);
                }
                qaExportToast("QA TXT saved");
            } catch (IOException | RuntimeException error) {
                android.util.Log.e("AutoQA", "Report save failed", error);
                qaExportToast("QA report save failed");
            }
        }, "qa-report-save-picker").start();
    }

    private void writeQaBundle(File report, OutputStream destination) throws IOException {
        if (destination == null) throw new IOException("Cannot open ZIP");
        File session = report.getParentFile();
        File evidence = new File(session, "qa-evidence").getCanonicalFile();
        if (!session.equals(evidence.getParentFile()) || !evidence.getName().equals("qa-evidence"))
            throw new IOException("Invalid QA evidence directory");
        File[] shots = evidence.listFiles();
        if (shots == null) throw new IOException("Cannot read QA evidence");
        Arrays.sort(shots, Comparator.comparing(File::getName));
        String folder = session.getName() + "/";
        try (ZipOutputStream zip = new ZipOutputStream(destination)) {
            zip.putNextEntry(new ZipEntry(folder + "auto-qa-report.txt"));
            copyQaReport(report, zip);
            zip.closeEntry();
            for (File shot : shots) {
                if (!shot.getName().matches("shot-L[0-9]+-X[0-9]+-Y[0-9]+-V[0-9]+-S[0-9]+-(OK|PANEL|SPRITE|ISSUE)\\.bmp")) continue;
                File safe = shot.getCanonicalFile();
                if (!evidence.equals(safe.getParentFile()) || !safe.equals(shot)
                        || !safe.isFile() || safe.length() <= 0 || safe.length() > 64L * 1024 * 1024) continue;
                // Keep native BMP if Android cannot decode/encode it. Never
                // drop the diagnostic shot just because PNG conversion failed.
                byte[] png = null;
                Bitmap bitmap = null;
                try {
                    BitmapFactory.Options bounds = new BitmapFactory.Options();
                    bounds.inJustDecodeBounds = true;
                    BitmapFactory.decodeFile(safe.getAbsolutePath(), bounds);
                    if (bounds.outWidth > 0 && bounds.outHeight > 0
                            && (long) bounds.outWidth * bounds.outHeight <= 12000000) {
                        bitmap = BitmapFactory.decodeFile(safe.getAbsolutePath());
                        if (bitmap != null) {
                            ByteArrayOutputStream bytes = new ByteArrayOutputStream();
                            if (bitmap.compress(Bitmap.CompressFormat.PNG, 100, bytes)) png = bytes.toByteArray();
                        }
                    }
                } catch (RuntimeException | OutOfMemoryError error) {
                    android.util.Log.w("AutoVK", "Keeping original BMP", error);
                } finally {
                    if (bitmap != null) bitmap.recycle();
                }
                String name = safe.getName();
                if (png != null) {
                    zip.putNextEntry(new ZipEntry(folder + name.substring(0, name.length() - 4) + ".png"));
                    zip.write(png);
                } else {
                    zip.putNextEntry(new ZipEntry(folder + name));
                    copyQaReport(safe, zip);
                }
                zip.closeEntry();
            }
        }
    }

    @android.annotation.TargetApi(Build.VERSION_CODES.Q)
    private void publishQaBundle(File report, String name) throws IOException {
        ContentValues values = new ContentValues();
        values.put(MediaStore.MediaColumns.DISPLAY_NAME, name);
        values.put(MediaStore.MediaColumns.MIME_TYPE, "application/zip");
        values.put(MediaStore.MediaColumns.RELATIVE_PATH, exportPath(Environment.DIRECTORY_DOWNLOADS));
        values.put(MediaStore.MediaColumns.IS_PENDING, 1);
        Uri destination = getContentResolver().insert(
                MediaStore.Downloads.getContentUri(MediaStore.VOLUME_EXTERNAL_PRIMARY), values);
        if (destination == null) throw new IOException("Cannot create QA ZIP");
        boolean published = false;
        try {
            try (OutputStream out = getContentResolver().openOutputStream(destination, "w")) {
                writeQaBundle(report, out);
            }
            ContentValues ready = new ContentValues();
            ready.put(MediaStore.MediaColumns.IS_PENDING, 0);
            if (getContentResolver().update(destination, ready, null, null) != 1)
                throw new IOException("Cannot publish QA ZIP");
            published = true;
        } finally {
            if (!published) getContentResolver().delete(destination, null, null);
        }
    }

    private void exportQaBundle(String reportPath) {
        if (!qaBundleSaving.compareAndSet(false, true)) {
            qaExportToast("QA ZIP is already saving");
            return;
        }
        try {
            new Thread(() -> {
                try {
                    File report = checkedQaReport(reportPath);
                    String name = qaReportName(report).replace(".txt", ".zip");
                    if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
                        publishQaBundle(report, name);
                        qaExportToast("QA ZIP saved in " + exportPath(Environment.DIRECTORY_DOWNLOADS));
                    } else {
                        File dir = getExternalFilesDir(Environment.DIRECTORY_DOWNLOADS);
                        if (dir == null) throw new IOException("Downloads unavailable");
                        File target = new File(dir, exportFolderName());
                        if (!target.isDirectory() && !target.mkdirs()) throw new IOException("Cannot create ZIP directory");
                        File zip = new File(target, name);
                        if (zip.exists()) zip = new File(target, UUID.randomUUID() + "-" + name);
                        boolean saved = false;
                        try {
                            try (OutputStream out = new FileOutputStream(zip)) { writeQaBundle(report, out); }
                            saved = true;
                        } finally {
                            if (!saved) zip.delete();
                        }
                        qaExportToast("QA ZIP saved in app " + exportPath(Environment.DIRECTORY_DOWNLOADS));
                    }
                } catch (IOException | RuntimeException | OutOfMemoryError error) {
                    android.util.Log.e("AutoVK", "Bundle export failed", error);
                    qaExportToast("QA ZIP failed; evidence retained, retry SAVE ZIP");
                } finally {
                    qaBundleSaving.set(false);
                }
            }, "auto-vk-bundle").start();
        } catch (RuntimeException | OutOfMemoryError error) {
            qaBundleSaving.set(false);
            qaExportToast("QA ZIP could not start; retry SAVE ZIP");
        }
    }

    // Native export modes: 0 = summary to clipboard, 1 = save full TXT or ZIP if evidence exists,
    // 3 = bundle all diagnostic evidence in one ZIP (never savegames).
    // 2 = explicitly open Android sharing. No upload or app launch on save.
    public void exportAutoQaReport(String reportPath, String summary, int mode) {
        boolean passive = new File(reportPath).getName().equals("auto-diagnostics-report.txt");
        if (!passive && (mode == 3 || (mode == 1 && new File(new File(reportPath).getParentFile(), "qa-evidence").isDirectory()))) {
            exportQaBundle(reportPath);
            return;
        }
        if (mode == 0) {
            runOnUiThread(() -> {
                ClipboardManager clipboard = (ClipboardManager) getSystemService(CLIPBOARD_SERVICE);
                if (clipboard == null) {
                    Toast.makeText(this, "Clipboard unavailable", Toast.LENGTH_SHORT).show();
                    return;
                }
                clipboard.setPrimaryClip(ClipData.newPlainText("DevX - Helys Engine QA", summary));
                Toast.makeText(this, "QA summary copied", Toast.LENGTH_SHORT).show();
            });
            return;
        }

        if (mode == 1) {
            new Thread(() -> {
                try {
                    File source = checkedQaReport(reportPath);
                    if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
                        try {
                            saveQaToDownloads(source);
                            return;
                        } catch (IOException | RuntimeException error) {
                            android.util.Log.w("AutoQA", "Downloads save failed; trying picker", error);
                        }
                    }
                    chooseQaDestination(source);
                } catch (IOException | RuntimeException error) {
                    android.util.Log.e("AutoQA", "Report save failed", error);
                    qaExportToast("QA report save failed");
                }
            }, "qa-report-save").start();
            return;
        }
        if (mode != 2) return;

        // Snapshot only the diagnostic TXT into a dedicated private cache
        // directory. Never expose the QA save archive or arbitrary files.
        new Thread(() -> {
            File snapshot = null;
            try {
                File source = checkedQaReport(reportPath);
                File dir = new File(getCacheDir(), "qa-report-share");
                if (!dir.isDirectory() && !dir.mkdirs())
                    throw new IOException("Cannot create report cache");
                snapshot = new File(dir, exportFilePrefix() + "-qa-" + UUID.randomUUID() + ".txt");
                try (FileInputStream in = new FileInputStream(source);
                     FileOutputStream out = new FileOutputStream(snapshot)) {
                    byte[] buffer = new byte[32768];
                    int count;
                    while ((count = in.read(buffer)) != -1) out.write(buffer, 0, count);
                }
                Uri uri = new Uri.Builder().scheme("content")
                        .authority(getPackageName() + ".qareports")
                        .appendPath(snapshot.getName()).build();
                runOnUiThread(() -> {
                    try {
                        Intent send = new Intent(Intent.ACTION_SEND);
                        send.setType("text/plain");
                        send.putExtra(Intent.EXTRA_STREAM, uri);
                        send.putExtra(Intent.EXTRA_TEXT, summary);
                        send.setClipData(ClipData.newRawUri("DevX - Helys Engine QA report", uri));
                        send.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
                        Intent chooser = Intent.createChooser(send, "Share DevX - Helys Engine QA report");
                        chooser.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
                        startActivity(chooser);
                    } catch (RuntimeException error) {
                        Toast.makeText(this, "Cannot open report sharing", Toast.LENGTH_LONG).show();
                    }
                });
            } catch (IOException | RuntimeException error) {
                if (snapshot != null) snapshot.delete();
                android.util.Log.e("AutoQA", "Report export failed", error);
                runOnUiThread(() -> Toast.makeText(this, "QA report export failed", Toast.LENGTH_LONG).show());
            }
        }, "qa-report-export").start();
    }

	public static native boolean areFontsOutOfDate(String fonts_mpq);
}
