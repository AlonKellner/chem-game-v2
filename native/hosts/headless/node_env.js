// (Stage 254, R-CORE-3) chem_tool for wasm32 under Node: the process's environment as the program's (Emscripten's
// getenv reads its own ENV, not Node's): LAB_THREADS, LAB_CHECK, CHEM_REPO_ROOT as on a native build.
Module.preRun = Module.preRun || [];
Module.preRun.push(() => {
	for (const [key, value] of Object.entries(process.env)) {
		ENV[key] = value;
	}
});
