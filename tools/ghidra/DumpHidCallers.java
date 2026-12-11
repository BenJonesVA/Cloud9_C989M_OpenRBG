// Headless: decompile functions that reference HID/IO imports, plus callers up to N levels.
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.util.*;

public class DumpHidCallers extends GhidraScript {
  static final String[] TARGETS = {"HidD_SetFeature","HidD_GetFeature","WriteFile","ReadFile",
      "HidD_GetAttributes","HidP_GetCaps","HidD_GetProductString","SetupDiGetClassDevsW","SetupDiGetClassDevsA","CreateFileW","CreateFileA","DeviceIoControl"};
  public void run() throws Exception {
    String[] args = getScriptArgs();
    File out = new File(args[0]); int depth = args.length > 1 ? Integer.parseInt(args[1]) : 3;
    PrintWriter pw = new PrintWriter(new FileWriter(out));
    DecompInterface d = new DecompInterface(); d.openProgram(currentProgram);
    FunctionManager fm = currentProgram.getFunctionManager();
    Map<Function,String> why = new LinkedHashMap<>();
    Deque<Object[]> q = new ArrayDeque<>();
    for (String t : TARGETS) {
      for (Symbol s : currentProgram.getSymbolTable().getSymbols(t)) {
        Set<Reference> refs = new HashSet<>();
        for (Reference r : getReferencesTo(s.getAddress())) refs.add(r);
        // thunks / IAT pointers: follow one level
        for (Reference r : new ArrayList<>(refs)) {
          Function f = fm.getFunctionContaining(r.getFromAddress());
          if (f != null && f.isThunk()) for (Reference r2 : getReferencesTo(f.getEntryPoint())) refs.add(r2);
        }
        for (Reference r : refs) {
          Function f = fm.getFunctionContaining(r.getFromAddress());
          if (f != null && !f.isThunk() && !why.containsKey(f)) { why.put(f, "calls " + t); q.add(new Object[]{f, 0}); }
        }
      }
    }
    while (!q.isEmpty()) {
      Object[] e = q.poll(); Function f = (Function) e[0]; int lv = (Integer) e[1];
      if (lv >= depth) continue;
      for (Function c : f.getCallingFunctions(monitor)) {
        if (!why.containsKey(c)) { why.put(c, "caller(L" + (lv+1) + ") of " + f.getName()); q.add(new Object[]{c, lv+1}); }
      }
    }
    pw.println("// " + why.size() + " functions");
    for (Map.Entry<Function,String> e : why.entrySet()) pw.println("// " + e.getKey().getEntryPoint() + " " + e.getKey().getName() + " : " + e.getValue());
    for (Map.Entry<Function,String> e : why.entrySet()) {
      DecompileResults r = d.decompileFunction(e.getKey(), 120, monitor);
      pw.println("\n// ===== " + e.getKey().getEntryPoint() + " " + e.getKey().getName() + " (" + e.getValue() + ")");
      pw.println(r.decompileCompleted() ? r.getDecompiledFunction().getC() : "// decompile failed: " + r.getErrorMessage());
    }
    pw.close();
  }
}
