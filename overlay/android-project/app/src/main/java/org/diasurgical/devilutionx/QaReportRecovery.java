package org.diasurgical.devilutionx;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

// Pure file parser: only completed CAP rows count as samples. A missing
// terminal marker means interrupted/unknown, not proof of a native crash.
final class QaReportRecovery {
    private static final Pattern SAMPLE = Pattern.compile("^L(\\d+) (?:X\\d+ Y\\d+ )?V\\d+ (OK|PARTIAL|ERR|CAP ERR)(?: .*|$)");
    private static final Pattern LEVEL = Pattern.compile("^L(\\d+) complete: ([OPE])$");
    private static final Pattern END = Pattern.compile("^AUTO (?:complete|cancelled|stopped: .+) samples=\\d+ OK=\\d+ PARTIAL=\\d+ ERR=\\d+$");

    private QaReportRecovery() {}

    static File findLatest(File root) throws IOException {
        root = root.getCanonicalFile();
        File[] dirs = root.listFiles();
        if (dirs == null) return null;
        File latest = null;
        for (File entry : dirs) {
            if (!entry.getName().startsWith("fps-auto-qa-") || !entry.isDirectory()) continue;
            File dir = entry.getCanonicalFile();
            if (!root.equals(dir.getParentFile()) || !entry.equals(dir)) continue;
            File candidate = new File(dir, "auto-qa-report.txt").getCanonicalFile();
            if (!dir.equals(candidate.getParentFile()) || !candidate.isFile()
                    || !candidate.getName().equals("auto-qa-report.txt")) continue;
            if (latest == null || candidate.lastModified() > latest.lastModified()
                    || (candidate.lastModified() == latest.lastModified()
                        && candidate.getPath().compareTo(latest.getPath()) > 0))
                latest = candidate;
        }
        return latest;
    }

    static String summarize(File report) throws IOException {
        long ok = 0, partial = 0, err = 0;
        char[] levels = new char[17];
        Arrays.fill(levels, '-');
        String[] firstIssue = new String[17];
        String config = "", version = "", last = "", pending = "", terminal = "";
        try (BufferedReader in = new BufferedReader(new InputStreamReader(
                new FileInputStream(report), StandardCharsets.UTF_8))) {
            String line;
            while ((line = in.readLine()) != null) {
                if (line.isEmpty()) continue;
                last = clip(line);
                if (line.startsWith("SESSION START ")) version = clip(line);
                if (line.startsWith("Diablo campaign ")) config = clip(line);
                if (line.startsWith("BEGIN ")) pending = clip(line);
                if (line.startsWith("END ")) pending = "";
                Matcher sample = SAMPLE.matcher(line);
                if (sample.matches()) {
                    int level = Integer.parseInt(sample.group(1));
                    String status = sample.group(2);
                    // Incomplete final write cannot be credited as a successful
                    // capture. Native OK/PARTIAL rows always contain counts.
                    if (("OK".equals(status) || "PARTIAL".equals(status))
                            && !(line.contains(" M=") && line.contains(" MeshSkipped=")))
                        continue;
                    if ("OK".equals(status)) ++ok;
                    else {
                        if ("PARTIAL".equals(status)) ++partial;
                        else ++err;
                        if (level >= 0 && level < firstIssue.length && firstIssue[level] == null)
                            firstIssue[level] = clip(line);
                    }
                    pending = "";
                }
                Matcher completed = LEVEL.matcher(line);
                if (completed.matches()) {
                    int level = Integer.parseInt(completed.group(1));
                    if (level >= 0 && level < levels.length) levels[level] = completed.group(2).charAt(0);
                }
                if (END.matcher(line).matches()) terminal = clip(line);
            }
        }
        StringBuilder text = new StringBuilder("Diablo FPS – recovered QA report");
        if (!version.isEmpty()) text.append('\n').append(version);
        if (!config.isEmpty()) text.append('\n').append(config);
        text.append('\n').append(terminal.isEmpty() ? "INTERRUPTED / no completion marker" : terminal)
                .append("\nRecorded samples: ").append(ok + partial + err)
                .append(" | OK ").append(ok).append(" | PARTIAL ").append(partial).append(" | ERR ").append(err)
                .append("\nCompleted levels 0–16: ").append(levels)
                .append("\nO=OK P=PARTIAL E=ERR -=unfinished/unknown");
        if (!terminal.isEmpty()) {
            String expected = " samples=" + (ok + partial + err) + " OK=" + ok
                    + " PARTIAL=" + partial + " ERR=" + err;
            if (!terminal.endsWith(expected))
                text.append("\nNOTE: terminal counts differ from recorded CAP rows (older builds counted levels).");
        }
        if (!pending.isEmpty()) text.append("\nLast pending operation: ").append(pending);
        if (!last.isEmpty()) text.append("\nLast recorded line: ").append(last);
        for (String issue : firstIssue) if (issue != null) text.append('\n').append(issue);
        return text.toString();
    }

    private static String clip(String line) {
        return line.length() <= 300 ? line : line.substring(0, 300) + "...";
    }
}
