package org.diasurgical.devilutionx;

public final class ExportIdentityTest {
    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    public static void main(String[] args) {
        String prod = "org.helys.engine";
        String debug = "org.helys.engine.dev";
        String personal = "org.helys.engine.private";
        check(ExportIdentity.folderName(prod).equals("DevX-Helys-Engine"), "public folder");
        check(ExportIdentity.folderName(debug).equals("DevX-Helys-Engine-Dev"), "debug folder");
        check(ExportIdentity.folderName(personal).equals("DevX-Helys-Engine-Private"), "private folder");
        check(!ExportIdentity.folderName("org.example.other").equals(ExportIdentity.folderName(prod)),
                "other package isolation");
        String uuid = "12345678-1234-1234-1234-123456789abc.txt";
        String snapshot = ExportIdentity.filePrefix(prod) + "-qa-" + uuid;
        check(ExportIdentity.isReportSnapshotName(prod, snapshot), "valid public snapshot");
        check(!ExportIdentity.isReportSnapshotName(debug, snapshot), "reject public name in debug");
        check(!ExportIdentity.isReportSnapshotName(personal, snapshot), "reject public name in private");
        check(ExportIdentity.isReportSnapshotName(prod, "diablo-qa-" + uuid), "legacy snapshot");
        check(!ExportIdentity.isReportSnapshotName(prod, "../" + snapshot), "reject traversal");
        check(!ExportIdentity.isReportSnapshotName(prod, snapshot + ".zip"), "reject non-TXT");
        check(!ExportIdentity.isReportSnapshotName(prod, null), "reject null");
        System.out.println("Export identity checks passed");
    }
}
