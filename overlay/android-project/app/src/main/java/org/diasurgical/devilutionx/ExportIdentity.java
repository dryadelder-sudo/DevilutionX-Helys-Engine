package org.diasurgical.devilutionx;

import java.util.Locale;
import java.util.regex.Pattern;

// Keep exported files separate from private previews and debug installations.
// Android's app-specific files already use the application package identity.
final class ExportIdentity {
    private ExportIdentity() {}

    static String folderName(String packageName) {
        if ("org.helys.engine".equals(packageName)) return "DevX-Helys-Engine";
        if ("org.helys.engine.dev".equals(packageName)) return "DevX-Helys-Engine-Dev";
        if ("org.helys.engine.private".equals(packageName)) return "DevX-Helys-Engine-Private";
        return "DevX-Helys-Engine-" + packageName;
    }

    static String filePrefix(String packageName) {
        return folderName(packageName).toLowerCase(Locale.ROOT);
    }

    static boolean isReportSnapshotName(String packageName, String name) {
        if (name == null) return false;
        String suffix = "[0-9a-f-]{36}\\.txt";
        return name.matches(Pattern.quote(filePrefix(packageName) + "-qa-") + suffix)
                || name.matches("diablo-qa-" + suffix); // Existing private cache URI compatibility.
    }
}
