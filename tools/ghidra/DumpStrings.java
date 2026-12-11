// Headless: dump defined strings with addresses and their referencing functions.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import ghidra.program.util.DefinedStringIterator;
import java.io.*;
public class DumpStrings extends GhidraScript {
  public void run() throws Exception {
    PrintWriter pw = new PrintWriter(new FileWriter(getScriptArgs()[0]));
    for (Data dt : DefinedStringIterator.forProgram(currentProgram)) {
      StringBuilder fs = new StringBuilder();
      for (Reference r : getReferencesTo(dt.getAddress())) {
        Function f = getFunctionContaining(r.getFromAddress());
        if (f != null) fs.append(f.getName()).append(' ');
      }
      pw.println(dt.getAddress() + "\t" + String.valueOf(dt.getValue()).replace("\n","\\n") + "\t" + fs);
    }
    pw.close();
  }
}
