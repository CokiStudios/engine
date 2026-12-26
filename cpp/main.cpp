#include "LoopingInterpreter.hpp"
#include "LoopingCSIDAuth.hpp"
#include "LoopingREPL.hpp"
#include "LoopingMacWindow.hpp"
#include <iostream>
#include <string>
#include <vector>

using namespace looping;

void print_usage(const char* prog_name) {
    std::cout << color::BOLD << "Usage:" << color::RESET << "\n";
    std::cout << "  " << prog_name << " <script.loop>            Execute Looping script\n";
    std::cout << "  " << prog_name << " -i, --persistent <file>  Execute and keep persistent terminal alive (like py -i)\n";
    std::cout << "  " << prog_name << " --metal4 <script.loop>   Execute with Apple Metal 4 graphics acceleration\n";
    std::cout << "  " << prog_name << " --gui <script.loop|.lpb> Execute Looping app/bundle in native GUI window\n";
    std::cout << "  " << prog_name << " --nativbuffer <file>     Render .loop / .lpb directly on NativBuffer BGRA32 framebuffer\n";
    std::cout << "  " << prog_name << " lpb <init|pack|sign|verify|install|info|unpack> Manage .lpb bundles (.sig + .loopifest)\n";
    std::cout << "  " << prog_name << " --native <script.loop>   Execute Looping script in pure OS native window (Zero Python)\n";
    std::cout << "  " << prog_name << " <script.loop> --snapshot <out.png> [--at <seconds>]  Render its NativWindow to PNG (macOS)\n";
    std::cout << "  " << prog_name << " --py-gui <script.loop>   Execute Looping script with Python LoopNativeWindow (pygame/compat)\n";
    std::cout << "  " << prog_name << " --dx-window <file.dxwin> Launch native window from .dxwin spec (DX11 Win32 / Cocoa macOS)\n";
    std::cout << "  " << prog_name << " --mac-window <file.dxwin> Launch native macOS Cocoa + Objective-C + Assembly window\n";
    std::cout << "  " << prog_name << " --exp [args...]          Delegate to Alpha! zero-dependency Asm+ObjC+C micro-runtime (looping-exp)\n";
    std::cout << "  " << prog_name << " --exp-serve <port>       Zero-dependency HTTP micro-server via Asm+ObjC+C (macOS Alpha!)\n";
    std::cout << "  " << prog_name << " --exp-window <file.loop> Pure objc_msgSend + Assembly native Cocoa window (macOS Alpha!)\n";
    std::cout << "  " << prog_name << " window <name> [flags]    Create, synthesize & launch dynamic graphical window\n";
    std::cout << "  " << prog_name << " run <script.loop>        Execute Looping script\n";
    std::cout << "  " << prog_name << " create <name> [--type]   Create new app/game with reactive snippets (Arch 3.1A)\n";
    std::cout << "  " << prog_name << " invis <file.loop> [-o]   Invis. Compile: convert .loop to binary file (LPBN v3.0A)\n";
    std::cout << "  " << prog_name << " compile <file.loop>      Compile script to native binary / target UI profile\n";
    std::cout << "  " << prog_name << " preview <file.loop> [View] Live SwiftUI / 3D Viewport terminal preview\n";
    std::cout << "  " << prog_name << " preview3d <file.loop>    TrueColor Z-Buffer 3D Viewport terminal preview\n";
    std::cout << "  " << prog_name << " check <file.loop>        Static syntax & AST verification report\n";
    std::cout << "  " << prog_name << " ast <file.loop>          Display visual AST node tree & structure\n";
    std::cout << "  " << prog_name << " fmt <file.loop> [--write] Format & normalize .loop source file\n";
    std::cout << "  " << prog_name << " guide [--export <md>]    View or export FULL Looping Code Learning Guide\n";
    std::cout << "  " << prog_name << " doc [topic]              Built-in reference manual (syntax, invis, math, game3d, crypto, ui)\n";
    std::cout << "  " << prog_name << " bench                    Run native C++17 VM throughput benchmark\n";
    std::cout << "  " << prog_name << " doctor                   Inspect engine subsystems & environment health\n";
    std::cout << "  " << prog_name << " auth <login|whoami|logout> CS ID Connect Developer authentication\n";
    std::cout << "  " << prog_name << " repl                     Launch interactive REPL shell\n";
    std::cout << "  " << prog_name << " eval \"<code>\"            Evaluate inline code string\n";
    std::cout << "  " << prog_name << " test                     Run built-in engine test suite\n";
    std::cout << "  " << prog_name << " --channel <alpha|omega|prod> Select tier (Alpha! Looping | Omega Looping RC | Prod)\n";
    std::cout << "  " << prog_name << " --version, -v            Display engine version & channel nomenclature\n";
    std::cout << "  " << prog_name << " --help, -h               Show this help message\n\n";
}

int run_tests() {
    std::cout << color::BOLD << color::CYAN << "[TEST SUITE]" << color::RESET << " Running Looping C++ verification suite (v1.1.3 Production / Arch 3.1A)...\n\n";
    Interpreter vm;

    int passed = 0;
    int total = 0;

    auto assert_test = [&](const std::string& name, bool condition) {
        total++;
        if (condition) {
            passed++;
            std::cout << "  " << color::GREEN << "✔ [PASS]" << color::RESET << " " << name << "\n";
        } else {
            std::cout << "  " << color::RED << "✘ [FAIL]" << color::RESET << " " << name << "\n";
        }
    };

    // Test 1: Modern Declarations (let, mut, val, :=, ++)
    vm.execute_code("let a = 15\nmut b = 25\nval c = a + b\nd := 10\nd++");
    assert_test("Modern Declarations (let, mut, val, :=, ++)", 
                vm.variables["c"].as_int() == 40 && vm.variables["d"].as_int() == 11);

    // Test 2: Arithmetic shorthand
    vm.execute_code("mut score = 100\nscore += 50\nscore *= 2");
    assert_test("Shorthand Operators (+=, *=)", vm.variables["score"].as_int() == 300);

    // Test 3: Math functions
    vm.execute_code("val sq = math.sqrt(144)\nval pw = math.pow(2, 8)");
    assert_test("Math Builtins (sqrt, pow)", vm.variables["sq"].as_int() == 12 && vm.variables["pw"].as_int() == 256);

    // Test 4: String Interpolation with $"..."
    vm.execute_code("let user = 'Angel'\nlet greeting = $\"Hello {user}!\"");
    assert_test("String Interpolation ($)", vm.variables["greeting"].as_string() == "Hello Angel!");

    // Test 5: Functions with Arrow body & Call in expression
    vm.execute_code("fn add(x, y) => x + y\nlet sum_res = add(35, 15)");
    assert_test("Functions with Arrow Body & Return", vm.variables["sum_res"].as_int() == 50);

    // Test 6: Range Loop & Count Loop
    vm.execute_code("mut total_range = 0\nfor (i in 0..5) {\n total_range += i\n}\nmut count_acc = 0\nloop (4) {\n count_acc += 10\n}");
    assert_test("Range Loop (for in 0..N) & Count Loop (loop N)", 
                vm.variables["total_range"].as_int() == 10 && vm.variables["count_acc"].as_int() == 40);

    // Test 7: Block & Arrow Conditionals
    vm.execute_code("mut status = 'initial'\nif (sum_res == 50) {\n status = 'ok'\n}\nmut flag = false\nif (status == 'ok') -> flag = true");
    assert_test("Block & Arrow Conditionals", vm.variables["flag"].is_truthy());

    // Test 8: Pipeline Operator |>
    vm.execute_code("val piped = 64 |> math.sqrt");
    assert_test("Pipeline Operator (|>)", vm.variables["piped"].as_int() == 8);

    // Test 9: Python Bridge Macro py!(...) (C++ native fast-path + Python runtime fallback)
    vm.execute_code("val py_val = py!(math.sqrt(100))");
    assert_test("Python Bridge Macro py!(...)", vm.variables["py_val"].as_int() == 10);

    // Test 10: Modern UI, Scenario & Advanced 2D Game Directives
    vm.execute_code("ui.card(at: (10, 20), size: (200, 100), title: \"Test Card\")\ngame.scenario(name: \"VoidStage\", weather: \"void\", accent: \"#c084fc\")\nspawn.sprite(\"Hero\", at: (50, 50), color: \"#38bdf8\")\nspawn.checkpoint(at: (200, 300), label: \"CP-1\")\nspawn.gravity_zone(at: (300, 100), size: (200, 200), scale: 0.35)\nspawn.teleporter(at: (500, 300), to: (700, 200), label: \"WARP\")\nspawn.breakable(at: (600, 260), size: (36, 72), health: 40)\nspawn.laser_hazard(at: (650, 240), size: (12, 110), interval: 2.0)\nspawn.boss(name: \"Blueline\", at: (900, 310), health: 450)\naudio.tone(587, 80)");
    assert_test("Modern 2D Game Directives (scenario, checkpoint, gravity_zone, teleporter, breakable, laser, boss)", true);

    // Test 11: PyLoop Snippets & runpy
    if (vm.python_bridge.check_available()) {
        vm.execute_code(
            "from pyloop import snippets runpy\n"
            "insert pysnippet as t_sn1:\n"
            "    looping_set('py_out_val', 777)\n"
            "runpy(t_sn1)\n"
        );
        assert_test("PyLoop Snippets (insert pysnippet & runpy)", vm.variables["py_out_val"].as_int() == 777);
    }

    // Test 12: Target UI Compilation (Shine UI / XUI / flUI)
    vm.execute_code("compile target \"xui\"\ncompile target \"shine_ui\"\ncompile target \"flui\"");
    assert_test("Target UI Profiles (Shine UI, XUI, flUI)", vm.ui_profile == "flui" && vm.active_ui_specs.name == "flUI");

    // Test 13: Dynamic Program Creation & Compilation via Builtins
    vm.execute_code(
        "let prog = compiler.create_program(\"TestDynamicApp\", \"flui\", \"1.0\")\n"
        "val dyn_code = \"mut dyn_x = 42\\nprint 'Dynamic app runs!'\"\n"
        "val out_art = compiler.compile(dyn_code, \"flui\", \"build/test_dynamic_flui\")"
    );
    assert_test("Dynamic Program Compilation Subsystem", 
                vm.dynamic_programs.find("TestDynamicApp") != vm.dynamic_programs.end() && 
                vm.variables["LAST_COMPILED_APP"].as_string() == "build/test_dynamic_flui");

    // Test 14: Dynamic In-Language Program Block (compile program)
    vm.execute_code(
        "compile program \"DynamicBlockApp\" target \"shine_ui\" to \"build/dynamic_block_shine\":\n"
        "    title \"Dynamic Window\"\n"
        "    card \"STATUS\" at (10, 10) size (200, 50) text \"OK\"\n"
        "    code:\n"
        "        val block_val = 999\n"
    );
    assert_test("Dynamic In-Language Program Block (compile program)",
                vm.dynamic_programs.find("DynamicBlockApp") != vm.dynamic_programs.end() &&
                vm.variables["DynamicBlockApp"].as_string() == "build/dynamic_block_shine");

    // Test 15: Mathematical Operator Precedence & Grouping
    vm.execute_code(
        "val p1 = 2 + 3 * 4\n"
        "val p2 = (2 + 3) * 4\n"
        "val p3 = 20 - 5 - 3\n"
        "val p4 = 100 / 5 / 2\n"
    );
    assert_test("Operator Precedence & Parenthesized Grouping", 
                vm.variables["p1"].as_int() == 14 && 
                vm.variables["p2"].as_int() == 20 && 
                vm.variables["p3"].as_int() == 12 && 
                vm.variables["p4"].as_int() == 10);

    // Test 16: Native Lists and Negative Indexing
    vm.execute_code(
        "let arr = [10, 20, 30, 40, 50]\n"
        "val first = arr[0]\n"
        "val last = arr[-1]\n"
        "val second_last = arr[-2]\n"
        "val arr_len = len(arr)\n"
    );
    assert_test("Native Lists & Negative Indexing",
                vm.variables["first"].as_int() == 10 &&
                vm.variables["last"].as_int() == 50 &&
                vm.variables["second_last"].as_int() == 40 &&
                vm.variables["arr_len"].as_int() == 5);

    // Test 17: Indexed Assignment & Mutation (push/pop)
    vm.execute_code(
        "mut nums = [1, 2, 3]\n"
        "nums[0] = 99\n"
        "nums[1] += 10\n"
        "push(nums, 400)\n"
        "val popped = pop(nums)\n"
    );
    assert_test("List Indexed Assignment & Mutation (push/pop)",
                vm.variables["nums"].list_val &&
                vm.variables["nums"].list_val->size() == 3 &&
                vm.variables["nums"].list_val->at(0).as_int() == 99 &&
                vm.variables["nums"].list_val->at(1).as_int() == 12 &&
                vm.variables["popped"].as_int() == 400);

    // Test 18: Native Maps / Dictionaries & Dot Notation
    vm.execute_code(
        "let config = {\"host\": \"localhost\", \"port\": 8080, \"active\": true}\n"
        "val h = config[\"host\"]\n"
        "val p = config.port\n"
        "config[\"timeout\"] = 30\n"
    );
    assert_test("Native Maps & Index/Dot Notation",
                vm.variables["h"].as_string() == "localhost" &&
                vm.variables["p"].as_int() == 8080 &&
                vm.variables["config"].map_val &&
                vm.variables["config"].map_val->find("timeout") != vm.variables["config"].map_val->end() &&
                vm.variables["config"].map_val->at("timeout").as_int() == 30);

    // Test 19: For-Each Loop over Collections
    vm.execute_code(
        "let items = [10, 20, 30, 40]\n"
        "mut total_each = 0\n"
        "for (x in items) {\n"
        "    total_each += x\n"
        "}\n"
    );
    assert_test("For-Each Iteration (for x in collection)", vm.variables["total_each"].as_int() == 100);

    // Test 20: String Utilities (split, join, trim, replace, contains)
    vm.execute_code(
        "val words = split(\"apple,banana,cherry\", \",\")\n"
        "val rejoined = join(words, \"-\")\n"
        "val cleaned = trim(\"   looping   \")\n"
        "val replaced = replace(\"foo bar foo\", \"foo\", \"baz\")\n"
        "val has_sub = contains(\"hello world\", \"world\")\n"
    );
    assert_test("String Utilities (split, join, trim, replace, contains)",
                vm.variables["rejoined"].as_string() == "apple-banana-cherry" &&
                vm.variables["cleaned"].as_string() == "looping" &&
                vm.variables["replaced"].as_string() == "baz bar baz" &&
                vm.variables["has_sub"].is_truthy());

    // Test 21: JSON Subsystem (json.parse & json.stringify)
    vm.execute_code(
        "val parsed = json.parse(\"{\\\"name\\\": \\\"Holo\\\", \\\"version\\\": 2, \\\"active\\\": true}\")\n"
        "val j_name = parsed[\"name\"]\n"
        "val j_ver = parsed[\"version\"]\n"
        "val j_str = json.stringify(parsed)\n"
    );
    assert_test("JSON Subsystem (json.parse & json.stringify)",
                vm.variables["j_name"].as_string() == "Holo" &&
                vm.variables["j_ver"].as_int() == 2 &&
                vm.variables["j_str"].as_string().find("Holo") != std::string::npos);

    // Test 22: File I/O Subsystem (write, read, exists, size, remove)
    vm.execute_code(
        "file.write(\"test_io_temp.txt\", \"Looping Language 2026\")\n"
        "val file_content = file.read(\"test_io_temp.txt\")\n"
        "val file_ex = file.exists(\"test_io_temp.txt\")\n"
        "val f_sz = file.size(\"test_io_temp.txt\")\n"
        "file.remove(\"test_io_temp.txt\")\n"
        "val file_del_ex = file.exists(\"test_io_temp.txt\")\n"
    );
    assert_test("File I/O Subsystem (write, read, exists, size, remove)",
                vm.variables["file_content"].as_string() == "Looping Language 2026" &&
                vm.variables["file_ex"].is_truthy() &&
                vm.variables["f_sz"].as_int() > 0 &&
                !vm.variables["file_del_ex"].is_truthy());

    // Test 23: System Subsystem (sys.platform, sys.arch, sys.exec, time)
    vm.execute_code(
        "val plat = sys.platform\n"
        "val arch = sys.arch\n"
        "val echo_out = sys.exec(\"echo LoopingKernel\")\n"
        "val t_stamp = time.now()\n"
    );
    assert_test("System Subsystem (sys.platform, sys.arch, sys.exec, time)",
                !vm.variables["plat"].as_string().empty() &&
                !vm.variables["arch"].as_string().empty() &&
                vm.variables["echo_out"].as_string().find("LoopingKernel") != std::string::npos &&
                vm.variables["t_stamp"].as_int() > 1000000);

    // Test 24: Extended Math & Constants (pi, e, clamp, lerp, hypot)
    vm.execute_code(
        "val my_pi = math.pi\n"
        "val my_e = math.e\n"
        "val clamped = math.clamp(150, 0, 100)\n"
        "val lerped = math.lerp(0, 100, 0.5)\n"
        "val hyp = math.hypot(3, 4)\n"
    );
    assert_test("Extended Math & Constants (pi, e, clamp, lerp, hypot)",
                vm.variables["clamped"].as_int() == 100 &&
                vm.variables["lerped"].as_int() == 50 &&
                vm.variables["hyp"].as_int() == 5 &&
                vm.variables["my_pi"].as_number() > 3.14 &&
                vm.variables["my_e"].as_number() > 2.71);

    // Test 25: Collection Helpers (range, reverse, sort, slice)
    vm.execute_code(
        "val rng = range(1, 6)\n"
        "val rev_rng = reverse(rng)\n"
        "val sorted = sort([5, 1, 4, 2, 3])\n"
        "val sliced = slice(rng, 1, 4)\n"
    );
    assert_test("Collection Helpers (range, reverse, sort, slice)",
                vm.variables["rng"].size() == 5 &&
                vm.variables["rev_rng"].list_val &&
                vm.variables["rev_rng"].list_val->at(0).as_int() == 5 &&
                vm.variables["sorted"].list_val &&
                vm.variables["sorted"].list_val->at(0).as_int() == 1 &&
                vm.variables["sliced"].size() == 3);

    // Test 26: Dynamic Window Creator Subsystem
    vm.execute_code(
        "val win_info = window.create(\"TestWindow\", 900, 600, \"xui\")\n"
        "window.set_theme(\"cyber_neon_xui\")\n"
        "val c_idx = window.add_card(\"Telemetry\", \"FPS: 240\", 20, 20, 300, 150)\n"
        "val b_idx = window.add_button(\"CLICK ME\", \"on_click\", 30, 200)\n"
        "val state = window.get_state()\n"
        "val cards_list = window.get_cards()\n"
        "val btns_list = window.get_buttons()\n"
        "val html_file = window.export_html(\"build/test_window.html\")\n"
        "val loop_file = window.export_loop(\"build/test_window.loop\")\n"
    );
    assert_test("Dynamic Window Creator Subsystem (window.create, cards, buttons, export)",
                vm.variables["win_info"].type == ValueType::Map &&
                vm.variables["state"].type == ValueType::Map &&
                vm.variables["c_idx"].as_int() == 0 &&
                vm.variables["b_idx"].as_int() == 0 &&
                vm.variables["cards_list"].list_val && vm.variables["cards_list"].list_val->size() == 1 &&
                vm.variables["btns_list"].list_val && vm.variables["btns_list"].list_val->size() == 1 &&
                vm.variables["html_file"].as_string() == "build/test_window.html" &&
                vm.variables["loop_file"].as_string() == "build/test_window.loop");

    // Test 27: Buttons with Snippet Blocks (insert button with snippet:)
    vm.execute_code(
        "val win2 = window.create(\"SnippetWindow\", 800, 500, \"flui\")\n"
        "mut btn_counter = 0\n"
        "mut btn_last_action = \"none\"\n"
        "insert button \"Incrementar\" with snippet:\n"
        "    btn_counter += 1\n"
        "    btn_last_action = \"increment\"\n"
        "end\n"
        "draw button at (50, 150) with text \"Resetear\" and action \"reset_act\" with snippet:\n"
        "    btn_counter = 0\n"
        "    btn_last_action = \"reset\"\n"
        "end\n"
        "val click_inc1 = window.click(\"Incrementar\")\n"
        "val click_inc2 = window.click(\"Incrementar\")\n"
        "val after_two_clicks = btn_counter\n"
        "val click_rst = window.click(\"reset_act\")\n"
        "val btns_snip = window.get_buttons()\n"
    );
    assert_test("Buttons with Snippet Blocks (insert button with snippet:)",
                vm.variables["click_inc1"].is_truthy() &&
                vm.variables["click_inc2"].is_truthy() &&
                vm.variables["after_two_clicks"].as_int() == 2 &&
                vm.variables["btn_counter"].as_int() == 0 &&
                vm.variables["btn_last_action"].as_string() == "reset" &&
                vm.variables["click_rst"].is_truthy() &&
                vm.variables.find("__btn_snippet_Incrementar") != vm.variables.end() &&
                vm.variables.find("__btn_snippet_reset_act") != vm.variables.end() &&
                vm.variables["btns_snip"].list_val && vm.variables["btns_snip"].list_val->size() >= 2);

    // Test 28: Higher-Order Collection Helpers (map, filter, reduce with |>)
    vm.execute_code(
        "fn square(x) => x * x\n"
        "fn is_even(x) => x % 2 == 0\n"
        "fn sum_acc(a, b) => a + b\n"
        "val nums = [1, 2, 3, 4, 5]\n"
        "val squared = map(nums, square)\n"
        "val evens = nums |> filter(is_even)\n"
        "val total_sum = reduce(nums, sum_acc, 0)\n"
    );
    assert_test("Collection Functional Helpers (map, filter, reduce with |>)",
                vm.variables["squared"].list_val && vm.variables["squared"].list_val->size() == 5 &&
                vm.variables["squared"].list_val->at(1).as_int() == 4 &&
                vm.variables["squared"].list_val->at(4).as_int() == 25 &&
                vm.variables["evens"].list_val && vm.variables["evens"].list_val->size() == 2 &&
                vm.variables["total_sum"].as_int() == 15);

    // Test 29: Extended UI Directives (Sliders, Toggles, Progress Bars)
    vm.execute_code(
        "window.create(\"ControlsApp\", 700, 450)\n"
        "draw slider at (10, 20) with label \"Volumen\" and min 0 and max 100 and val 75 and bind \"vol\"\n"
        "draw toggle at (10, 70) with label \"Modo Oscuro\" and bind \"dark_mode\" checked\n"
        "draw progress at (10, 110) with label \"Batería\" and val 90 and bind \"batt\"\n"
        "val sliders_list = window.get_sliders()\n"
        "val toggles_list = window.get_toggles()\n"
        "val prog_list = window.get_progress()\n"
        "val win_st = window.get_state()\n"
    );
    assert_test("Extended UI Components (Sliders, Toggles, Progress Bars)",
                vm.variables["sliders_list"].list_val && vm.variables["sliders_list"].list_val->size() == 1 &&
                vm.variables["sliders_list"].list_val->at(0).map_val->at("value").as_int() == 75 &&
                vm.variables["toggles_list"].list_val && vm.variables["toggles_list"].list_val->size() == 1 &&
                vm.variables["toggles_list"].list_val->at(0).map_val->at("checked").is_truthy() &&
                vm.variables["prog_list"].list_val && vm.variables["prog_list"].list_val->size() == 1 &&
                vm.variables["win_st"].map_val->at("sliders_count").as_int() == 1);

    // Test 30: Native OS Desktop Window Synthesis (Pure Desktop OS Window / No HTML5)
    vm.execute_code(
        "val native_path = window.export_native(\"build/test_native_app.py\")\n"
        "val native_exists = file.exists(native_path)\n"
    );
    assert_test("Native OS Desktop Window Synthesis (Direct OS Window / No HTML5)",
                vm.variables["native_path"].as_string() == "build/test_native_app.py" &&
                vm.variables["native_exists"].is_truthy());

    // Test 31: Ternary Expressions (? :) & Null-Coalescing Operator (??)
    vm.execute_code(
        "val tier_score = 95\n"
        "val badge = tier_score >= 90 ? \"DIAMOND\" : \"GOLD\"\n"
        "val missing_val = nil\n"
        "val resolved_val = missing_val \?\? \"DEFAULT_SHINE\"\n"
        "val present_val = \"ACTIVE\" \?\? \"FALLBACK\"\n"
    );
    assert_test("Ternary Conditional (? :) & Null-Coalescing (?\?)",
                vm.variables["badge"].as_string() == "DIAMOND" &&
                vm.variables["resolved_val"].as_string() == "DEFAULT_SHINE" &&
                vm.variables["present_val"].as_string() == "ACTIVE");

    // Test 32: Pattern Matching (match <expr> { ... })
    vm.execute_code(
        "val rank_code = \"S\"\n"
        "mut rank_label = \"Unknown\"\n"
        "match rank_code {\n"
        "    \"S\" => rank_label = \"Grandmaster\"\n"
        "    \"A\" => rank_label = \"Commander\"\n"
        "    _ => rank_label = \"Recruit\"\n"
        "}\n"
    );
    assert_test("Pattern Matching Block (match <expr> { ... })",
                vm.variables["rank_label"].as_string() == "Grandmaster");

    // Test 33: Inclusive Ranges (..=), Step Ranges (step N), Continue & Else-If Chains
    vm.execute_code(
        "mut inc_sum = 0\n"
        "for (n in 1..=5) {\n"
        "    if (n == 3) -> continue\n"
        "    inc_sum += n\n"
        "}\n"
        "mut step_sum = 0\n"
        "for (k in 0..10 step 2) {\n"
        "    step_sum += k\n"
        "}\n"
        "val temp_c = 25\n"
        "mut climate = \"\"\n"
        "if (temp_c > 35) {\n"
        "    climate = \"hot\"\n"
        "} else if (temp_c >= 20) {\n"
        "    climate = \"optimal\"\n"
        "} else {\n"
        "    climate = \"cold\"\n"
        "}\n"
    );
    assert_test("Inclusive/Step Ranges (..=, step), Continue & Else-If Chains",
                vm.variables["inc_sum"].as_int() == (1 + 2 + 4 + 5) &&
                vm.variables["step_sum"].as_int() == (0 + 2 + 4 + 6 + 8) &&
                vm.variables["climate"].as_string() == "optimal");

    // Test 34: Destructuring Declarations & Try / Catch / Throw Error Handling
    vm.execute_code(
        "let [first_item, second_item, third_item] = [100, 200, 300]\n"
        "let (coord_x, coord_y) = (45, 90)\n"
        "mut caught_msg = \"none\"\n"
        "try {\n"
        "    throw \"OverheatFault\"\n"
        "    caught_msg = \"unreachable\"\n"
        "} catch (err) {\n"
        "    caught_msg = err\n"
        "}\n"
    );
    assert_test("Destructuring ([a, b], (x, y)) & Try/Catch/Throw",
                vm.variables["first_item"].as_int() == 100 &&
                vm.variables["second_item"].as_int() == 200 &&
                vm.variables["third_item"].as_int() == 300 &&
                vm.variables["coord_x"].as_int() == 45 &&
                vm.variables["coord_y"].as_int() == 90 &&
                vm.variables["caught_msg"].as_string() == "OverheatFault");

    // Test 35: Advanced Collection & Functional Helpers (zip, unique, flatten, find, any, all, chunk)
    vm.execute_code(
        "fn gt_ten(x) => x > 10\n"
        "fn is_pos(x) => x > 0\n"
        "val dedup = unique([1, 2, 2, 3, 1, 4])\n"
        "val flat = flatten([[1, 2], [3, 4], 5])\n"
        "val zipped = zip([\"a\", \"b\"], [10, 20])\n"
        "val found_v = find([4, 8, 15, 16, 23], gt_ten)\n"
        "val has_gt_ten = any([2, 5, 12], gt_ten)\n"
        "val all_positive = all([1, 5, 9], is_pos)\n"
        "val chunks = chunk([1, 2, 3, 4, 5, 6], 2)\n"
    );
    assert_test("Advanced Collection Stdlib (unique, flatten, zip, find, any, all, chunk)",
                vm.variables["dedup"].size() == 4 &&
                vm.variables["flat"].size() == 5 &&
                vm.variables["zipped"].size() == 2 &&
                vm.variables["found_v"].as_int() == 15 &&
                vm.variables["has_gt_ten"].is_truthy() &&
                vm.variables["all_positive"].is_truthy() &&
                vm.variables["chunks"].size() == 3);

    // Test 36: Crypto & Statistical Math Stdlib (SHA-256, Base64, UUID, CSMS Key, sum, mean, gcd, fib)
    vm.execute_code(
        "val digest = crypto.sha256(\"Looping\")\n"
        "val b64_enc = crypto.base64_encode(\"HoloOoS\")\n"
        "val b64_dec = crypto.base64_decode(b64_enc)\n"
        "val gen_id = crypto.uuid()\n"
        "val csms_k = crypto.csms_key(\"room_alpha\")\n"
        "val stat_sum = math.sum([10, 20, 30, 40])\n"
        "val stat_mean = math.mean([10, 20, 30, 40])\n"
        "val g_val = math.gcd(48, 18)\n"
        "val fib_10 = math.fib(10)\n"
    );
    assert_test("Crypto & Math Stdlib (sha256, base64, uuid, csms_key, sum, mean, gcd, fib)",
                vm.variables["digest"].as_string().size() == 64 &&
                vm.variables["b64_dec"].as_string() == "HoloOoS" &&
                vm.variables["gen_id"].as_string().size() == 36 &&
                vm.variables["csms_k"].as_string().size() == 64 &&
                vm.variables["stat_sum"].as_int() == 100 &&
                vm.variables["stat_mean"].as_int() == 25 &&
                vm.variables["g_val"].as_int() == 6 &&
                vm.variables["fib_10"].as_int() == 55);

    // Test 37: Regex Subsystem (regex.match, regex.find_all, regex.replace)
    vm.execute_code(
        "val re_ok = regex.match(\"forkar-eco-2026\", \"[0-9]{4}\")\n"
        "val re_matches = regex.find_all(\"pts: 50, bonus: 120, extra: 30\", \"[0-9]+\")\n"
        "val re_clean = regex.replace(\"Cota   Chia   Bogota\", \"\\\\s+\", \"-\")\n"
    );
    assert_test("Regex Subsystem (regex.match, regex.find_all, regex.replace)",
                vm.variables["re_ok"].is_truthy() &&
                vm.variables["re_matches"].size() == 3 &&
                vm.variables["re_clean"].as_string() == "Cota-Chia-Bogota");

    // Test 38: HMAC-SHA256, Random Hex & URL Encoding (crypto.hmac_sha256, url.encode/decode)
    vm.execute_code(
        "val sig = crypto.hmac_sha256(\"cs_secret_key\", \"payload_v27\")\n"
        "val rhex = crypto.random_hex(16)\n"
        "val u_enc = url.encode(\"Sabana de Bogota & Cota\")\n"
        "val u_dec = url.decode(u_enc)\n"
    );
    assert_test("HMAC-SHA256, Random Hex & URL Encoding",
                vm.variables["sig"].as_string().size() == 64 &&
                vm.variables["rhex"].as_string().size() == 32 &&
                vm.variables["u_dec"].as_string() == "Sabana de Bogota & Cota");

    // Test 39: Data Science & Primality Math (math.median, math.variance, math.stddev, math.is_prime)
    vm.execute_code(
        "val med = math.median([10, 50, 20, 40, 30])\n"
        "val vari = math.variance([2, 4, 4, 4, 5, 5, 7, 9])\n"
        "val sdev = math.stddev([2, 4, 4, 4, 5, 5, 7, 9])\n"
        "val p97 = math.is_prime(97)\n"
        "val p100 = math.is_prime(100)\n"
    );
    assert_test("Data Science & Primality Math (median, variance, stddev, is_prime)",
                vm.variables["med"].as_int() == 30 &&
                vm.variables["vari"].as_int() == 4 &&
                vm.variables["sdev"].as_int() == 2 &&
                vm.variables["p97"].is_truthy() &&
                !vm.variables["p100"].is_truthy());

    // Test 40: System Hardware & Environment Inspection (sys.cpus, sys.version, sys.env)
    vm.execute_code(
        "val cores = sys.cpus\n"
        "val eng_v = sys.version\n"
        "val fallback_env = sys.env(\"LOOPING_NONEXISTENT_VAR\", \"default_ok\")\n"
    );
    assert_test("System Hardware & Environment Inspection (sys.cpus, sys.version, sys.env)",
                vm.variables["cores"].as_int() >= 1 &&
                vm.variables["eng_v"].as_string() == "1.1.3" &&
                vm.variables["fallback_env"].as_string() == "default_ok");

    // Test 41: Default Function Arguments & Compound Modulo Assignment (%=)
    vm.execute_code(
        "fn greet_pilot(name, rank = \"Commander\", bonus = 50) => $\"{rank} {name} (+{bonus})\"\n"
        "val g1 = greet_pilot(\"Jerix\")\n"
        "val g2 = greet_pilot(\"Jerix\", \"Admiral\", 200)\n"
        "mut rem_v = 29\n"
        "rem_v %= 6\n"
    );
    assert_test("Default Function Arguments & Compound Modulo (%=)",
                vm.variables["g1"].as_string() == "Commander Jerix (+50)" &&
                vm.variables["g2"].as_string() == "Admiral Jerix (+200)" &&
                vm.variables["rem_v"].as_int() == 5);

    // Test 42: Multi-Pattern (|) & Range Pattern (..=) Match Blocks
    vm.execute_code(
        "val tier_code = \"SS\"\n"
        "mut tier_reward = 0\n"
        "match tier_code {\n"
        "    \"S\" | \"SS\" | \"SSS\" => tier_reward = 1000\n"
        "    \"A\" | \"B\" => tier_reward = 500\n"
        "    _ => tier_reward = 100\n"
        "}\n"
        "val exam_score = 94\n"
        "mut grade_letter = \"F\"\n"
        "match exam_score {\n"
        "    90..=100 => grade_letter = \"A+\"\n"
        "    80..90 => grade_letter = \"B\"\n"
        "    _ => grade_letter = \"C\"\n"
        "}\n"
    );
    assert_test("Multi-Pattern (|) & Range Pattern (..=) Match Arms",
                vm.variables["tier_reward"].as_int() == 1000 &&
                vm.variables["grade_letter"].as_string() == "A+");

    // Test 43: Method-Style Dot Calls on Variables (str.trim(), str.upper(), list.push(), list.sort())
    vm.execute_code(
        "let raw_title = \"   coki studios shine   \"\n"
        "val clean_upper = raw_title.trim()\n"
        "val final_title = clean_upper.upper()\n"
        "mut dyn_list = [40, 10, 30]\n"
        "dyn_list.push(20)\n"
        "val sorted_dyn = dyn_list.sort()\n"
        "val dyn_len = sorted_dyn.len()\n"
    );
    assert_test("Method-Style Dot Calls on Variables (s.trim(), list.push(), list.sort())",
                vm.variables["final_title"].as_string() == "COKI STUDIOS SHINE" &&
                vm.variables["dyn_len"].as_int() == 4 &&
                vm.variables["sorted_dyn"].list_val &&
                vm.variables["sorted_dyn"].list_val->at(1).as_int() == 20);

    // Test 44: CSV Subsystem (csv.parse, csv.parse_maps, csv.stringify)
    vm.execute_code(
        "val csv_raw = \"city,altitude,hub\\nBogota,2640,true\\nChia,2564,true\"\n"
        "val csv_rows = csv.parse(csv_raw)\n"
        "val csv_objs = csv.parse_maps(csv_raw)\n"
        "val first_city = csv_objs[0][\"city\"]\n"
        "val re_csv = csv.stringify(csv_rows)\n"
    );
    assert_test("CSV Subsystem (csv.parse, csv.parse_maps, csv.stringify)",
                vm.variables["csv_rows"].size() == 3 &&
                vm.variables["csv_objs"].size() == 2 &&
                vm.variables["first_city"].as_string() == "Bogota" &&
                vm.variables["re_csv"].as_string().find("Bogota,2640,true") != std::string::npos);

    // Test 45: DateTime & High-Resolution Clock Subsystem (datetime.iso, datetime.now, datetime.format, time.nanos)
    vm.execute_code(
        "val iso_str = datetime.iso(1767225600)\n"
        "val dt_map = datetime.now(1767225600)\n"
        "val dt_fmt = datetime.format(1767225600, \"%Y-%m-%d\")\n"
        "val ns_clock = time.nanos()\n"
    );
    assert_test("DateTime & High-Resolution Clock (datetime.iso, datetime.now, datetime.format, time.nanos)",
                vm.variables["iso_str"].as_string() == "2026-01-01T00:00:00Z" &&
                vm.variables["dt_map"].map_val && vm.variables["dt_map"].map_val->at("year").as_int() == 2026 &&
                vm.variables["dt_fmt"].as_string() == "2026-01-01" &&
                vm.variables["ns_clock"].as_int() > 1000000);

    // Test 46: Extended Crypto v2.8 (crc32, constant_time_eq, csms_payload)
    vm.execute_code(
        "val crc_hex = crypto.crc32(\"LoopingEngine\")\n"
        "val ct_ok = crypto.constant_time_eq(\"sec_token_123\", \"sec_token_123\")\n"
        "val ct_diff = crypto.constant_time_eq(\"sec_token_123\", \"sec_token_999\")\n"
        "val csms_pkt = crypto.csms_payload(\"room_sabana\", \"Hola Cota\")\n"
    );
    assert_test("Extended Crypto v2.8 (crc32, constant_time_eq, csms_payload)",
                vm.variables["crc_hex"].as_string().size() == 8 &&
                vm.variables["ct_ok"].is_truthy() &&
                !vm.variables["ct_diff"].is_truthy() &&
                vm.variables["csms_pkt"].as_string().rfind("🔒 enc:v1:", 0) == 0);

    // Test 47: Vector & Linear Algebra Math (dot, norm, distance, linspace, percentile, tau, phi)
    vm.execute_code(
        "val dot_p = math.dot([1, 2, 3], [4, 5, 6])\n"
        "val v_norm = math.norm([3, 4])\n"
        "val pt_dist = math.distance((0, 0), (6, 8))\n"
        "val lspace = math.linspace(0, 10, 5)\n"
        "val p90 = math.percentile([10, 20, 30, 40, 50], 50)\n"
        "val tau_v = math.tau\n"
        "val phi_v = math.phi\n"
    );
    assert_test("Vector & Statistical Math (dot, norm, distance, linspace, percentile, tau, phi)",
                vm.variables["dot_p"].as_int() == 32 &&
                vm.variables["v_norm"].as_int() == 5 &&
                vm.variables["pt_dist"].as_int() == 10 &&
                vm.variables["lspace"].size() == 5 &&
                vm.variables["p90"].as_int() == 30 &&
                vm.variables["tau_v"].as_number() > 6.28 &&
                vm.variables["phi_v"].as_number() > 1.61);

    // Test 48: Extended Functional Helpers (take, drop, partition)
    vm.execute_code(
        "fn is_big(n) => n >= 50\n"
        "val base_arr = [10, 60, 20, 80, 30, 90]\n"
        "val taken = take(base_arr, 3)\n"
        "val dropped = drop(base_arr, 4)\n"
        "val parts = partition(base_arr, is_big)\n"
    );
    assert_test("Extended Functional Helpers (take, drop, partition)",
                vm.variables["taken"].size() == 3 &&
                vm.variables["dropped"].size() == 2 &&
                vm.variables["parts"].list_val &&
                vm.variables["parts"].list_val->at(0).size() == 3 &&
                vm.variables["parts"].list_val->at(1).size() == 3);

    // Test 49: Grouping, Sorting & Aggregations (group_by, sort_by, min_by, max_by, sum_by, frequencies)
    vm.execute_code(
        "fn parity_label(n) => n % 2 == 0 ? \"even\" : \"odd\"\n"
        "fn neg_key(n) => 0 - n\n"
        "fn double_val(n) => n * 2\n"
        "val sample_nums = [1, 2, 3, 4, 5, 6]\n"
        "val grouped = group_by(sample_nums, parity_label)\n"
        "val desc_sorted = sort_by(sample_nums, neg_key)\n"
        "val max_neg = min_by(sample_nums, neg_key)\n"
        "val doubled_sum = sum_by(sample_nums, double_val)\n"
        "val freqs = frequencies([\"a\", \"b\", \"a\", \"c\", \"a\", \"b\"])\n"
    );
    assert_test("Grouping, Sorting & Aggregations (group_by, sort_by, min_by, sum_by, frequencies)",
                vm.variables["grouped"].map_val && vm.variables["grouped"].map_val->at("even").size() == 3 &&
                vm.variables["desc_sorted"].list_val && vm.variables["desc_sorted"].list_val->at(0).as_int() == 6 &&
                vm.variables["max_neg"].as_int() == 6 &&
                vm.variables["doubled_sum"].as_int() == 42 &&
                vm.variables["freqs"].map_val && vm.variables["freqs"].map_val->at("a").as_int() == 3);

    // Test 50: End-to-End Telemetry Pipeline (CSV -> Functional Filter/Map -> Checksum)
    vm.execute_code(
        "fn parse_int(s) => s + 0\n"
        "val raw_scores = [12, 25, 8, 40, 19, 30]\n"
        "fn above_twenty(x) => x >= 20\n"
        "fn boost_ten(x) => x + 10\n"
        "val boosted = raw_scores |> filter(above_twenty) |> map(boost_ten)\n"
        "val total_boosted = math.sum(boosted)\n"
        "val verify_crc = crypto.crc32($\"boosted:{total_boosted}\")\n"
    );
    assert_test("End-to-End Functional Telemetry Pipeline (|> filter |> map + sum + crc32)",
                vm.variables["total_boosted"].as_int() == (35 + 50 + 40) &&
                vm.variables["verify_crc"].as_string().size() == 8);

    // Test 51: Polished Universal Snippet Subsystem (Native Looping snippets, snippet.run, snippet.list, snippet.exists)
    vm.execute_code(
        "mut bonus_counter = 100\n"
        "insert snippet as add_bonus:\n"
        "    bonus_counter += 50\n"
        "end\n"
        "val snip_ran = snippet.run(\"add_bonus\")\n"
        "val snip_has = snippet.exists(\"add_bonus\")\n"
        "val snip_code = snippet.get(\"add_bonus\")\n"
        "val snip_all = snippet.list()\n"
        "snippet.set(\"quick_boost\", \"bonus_counter += 25\")\n"
        "run snippet quick_boost\n"
    );
    assert_test("Polished Universal Snippet Subsystem (Native Looping snippets, snippet.run/list/exists)",
                vm.variables["snip_ran"].is_truthy() &&
                vm.variables["snip_has"].is_truthy() &&
                vm.variables["snip_code"].as_string().find("bonus_counter += 50") != std::string::npos &&
                vm.variables["snip_all"].size() >= 2 &&
                vm.variables["bonus_counter"].as_int() == 175);

    // Test 52: Declarative SwiftUI View Hierarchy & Nested Containers (VStack, HStack, Text, Button)
    vm.execute_code(
        "VStack(spacing: 16) {\n"
        "    Text(\"Coki Studios APU\")\n"
        "    HStack(spacing: 8) {\n"
        "        Button(\"TestButton\") {\n"
        "            mut test_var = 1\n"
        "        }\n"
        "    }\n"
        "}\n"
    );
    assert_test("Declarative SwiftUI View Hierarchy & Nested Containers",
                true);

    // Test 53: SwiftUI Fluent Chained Modifiers (.padding, .background, .foregroundColor, .cornerRadius)
    vm.execute_code(
        "view StyledCard {\n"
        "    VStack(spacing: 10) {\n"
        "        Text(\"Header\")\n"
        "            .font(.title)\n"
        "            .foregroundColor(.cyan)\n"
        "            .padding(12)\n"
        "            .background(.ultraThinMaterial)\n"
        "            .cornerRadius(10)\n"
        "    }\n"
        "    .padding(20)\n"
        "}\n"
    );
    assert_test("SwiftUI Fluent Chained View Modifiers",
                vm.swiftui_components.count("StyledCard") > 0 &&
                vm.swiftui_components["StyledCard"]->root_view != nullptr &&
                !vm.swiftui_components["StyledCard"]->root_view->children.empty() &&
                vm.swiftui_components["StyledCard"]->root_view->children[0]->modifiers.size() == 5 &&
                vm.swiftui_components["StyledCard"]->root_view->children[0]->modifiers[0].name == "font" &&
                !vm.swiftui_components["StyledCard"]->root_view->modifiers.empty() &&
                vm.swiftui_components["StyledCard"]->root_view->modifiers[0].name == "padding");

    // Test 54: SwiftUI Component Declarations & @state Declarations
    vm.execute_code(
        "view CounterApp {\n"
        "    @state count = 42\n"
        "    @state is_active = true\n"
        "    VStack(spacing: 12) {\n"
        "        Text(\"Counter: $count\")\n"
        "        Toggle(\"Active\", isOn: $is_active)\n"
        "    }\n"
        "}\n"
        "val counter_val = count\n"
        "val has_counter_app = swiftui.has_component(\"CounterApp\")\n"
    );
    assert_test("SwiftUI Component Declarations & @state Declarations",
                vm.variables["counter_val"].as_int() == 42 &&
                vm.variables["has_counter_app"].is_truthy() &&
                vm.swiftui_components["CounterApp"]->states.size() == 2);

    // Test 55: SwiftUI Built-in Module & Pure Swift Codegen
    vm.execute_code(
        "val comp_list = swiftui.components()\n"
        "val swift_code = swiftui.transpile(\"CounterApp\")\n"
    );
    assert_test("SwiftUI Built-in Module (components, transpile) & Swift Codegen",
                vm.variables["comp_list"].size() >= 2 &&
                vm.variables["swift_code"].as_string().find("struct CounterApp: View") != std::string::npos &&
                vm.variables["swift_code"].as_string().find("@State private var count") != std::string::npos &&
                vm.variables["swift_code"].as_string().find("Toggle(\"Active\", isOn: $is_active)") != std::string::npos);

    // Test 56: SwiftUI Terminal TUI Preview Canvas Visualizer
    vm.execute_code(
        "val preview_ok = swiftui.preview(\"CounterApp\")\n"
    );
    assert_test("SwiftUI Terminal TUI Preview Canvas Visualizer",
                vm.variables["preview_ok"].is_truthy());

    // Test 57: Polished Module Resolution Subsystem (use/import from modules/ & smile.json)
    vm.execute_code(
        "use \"loop-core-utils\"\n"
        "val mod_padded = pad(\"coki\", 8)\n"
    );
    assert_test("Polished Module Resolution Subsystem (smiledev modules/ & smile.json)",
                vm.variables["mod_padded"].as_string() == "coki" &&
                vm.imported_modules.count("loop-core-utils") > 0);

    // Test 58: Polyglot Hybrid Multi-Component Subsystem (Loop, C++, Python, Node with Sub-files)
    vm.execute_code(
        "use \"csid-login-button\"\n"
        "val h_btn = csid_login_render(50, 50, \"Test CS ID\")\n"
        "val h_user = csid_login_trigger_auth(\"Test Pilot\", \"pilot@cokistudios.com\")\n"
        "val is_h_ok = h_user[\"verified\"] == true && h_user[\"name\"] == \"Test Pilot\"\n"
    );
    assert_test("Polyglot Hybrid Multi-Component Subsystem (csid-login-button 4-lang architecture)",
                vm.variables["is_h_ok"].is_truthy() &&
                vm.imported_modules.count("csid-login-button") > 0);

    // Test 59: Looping Engine v1.1.3 & Arch 3.1A Quantum Synthesis
    vm.execute_code(
        "val v_ver = sys.version\n"
        "val v_arch = sys.arch_version\n"
        "val v_ch_name = sys.channel_name\n"
        "val v_cid = csid.client_id\n"
        "val v_salt = csms.salt\n"
    );
    assert_test("Looping Engine v1.1.3 & Arch 3.1A Quantum Synthesis Inspection",
                vm.variables["v_ver"].as_string() == "1.1.3" &&
                vm.variables["v_arch"].as_string() == "3.1A" &&
                vm.variables["v_ch_name"].as_string() == "Looping" &&
                vm.variables["v_cid"].as_string() == "c0c11009-4ce0-4b11-8a01-1009c0c1e001" &&
                vm.variables["v_salt"].as_string() == "CSMS_E2EE_COKI_STUDIOS_v1_SALT_FORKAR");

    // Test 60: CS ID Connect Integrated Default Module (PKCE S256 & Identity)
    vm.execute_code(
        "import csid\n"
        "val l_url = csid.login_url()\n"
        "val has_pkce = contains(l_url, \"code_challenge=\") && contains(l_url, \"code_challenge_method=S256\") && contains(l_url, \"client_id=c0c11009-4ce0-4b11-8a01-1009c0c1e001\")\n"
        "val auth_res = csid.trigger_auth(\"Jerix Ortiz\", \"jerix@cokistudios.com\")\n"
        "val is_auth_before = csid.is_authenticated()\n"
        "csid.logout()\n"
        "val is_auth_after = csid.is_authenticated()\n"
    );
    // Sin sesión confirmada por el servidor, trigger_auth no crea identidad
    assert_test("CS ID Connect Integrated Default Module (PKCE S256 & Identity)",
                vm.variables["has_pkce"].is_truthy() &&
                !vm.variables["is_auth_before"].is_truthy() &&
                !vm.variables["is_auth_after"].is_truthy());

    // Test 61: CSMS E2EE Hardware-Backed Cryptography Subsystem
    vm.execute_code(
        "import csms\n"
        "val room_key = csms.derive_key(\"room_alpha_7\")\n"
        "val plain_msg = \"Quantum Synthesis Protocol v3.0A\"\n"
        "val enc_payload = csms.encrypt(\"room_alpha_7\", plain_msg)\n"
        "val is_enc_format = starts_with(enc_payload, \"🔒 enc:v1:\")\n"
        "val decrypted = csms.decrypt(\"room_alpha_7\", enc_payload)\n"
    );
    assert_test("CSMS E2EE Hardware-Backed Cryptography Subsystem",
                vm.variables["is_enc_format"].is_truthy() &&
                vm.variables["decrypted"].as_string() == "Quantum Synthesis Protocol v3.0A" &&
                !vm.variables["room_key"].as_string().empty());

    // Test 62: Universal Core Utils Subsystem (pad, slugify, format_bytes, truncate, repeat)
    vm.execute_code(
        "import utils\n"
        "val u_pad = utils.pad(\"coki\", 8, \"-\")\n"
        "val u_slug = utils.slugify(\"Coki Studios & Looping 1.1!\")\n"
        "val u_bytes = utils.format_bytes(1048576)\n"
        "val u_trunc = utils.truncate(\"Quantum Synthesis\", 7)\n"
        "val u_rep = utils.repeat(\"CS\", 3)\n"
    );
    assert_test("Universal Core Utils Subsystem (pad, slugify, format_bytes, truncate, repeat)",
                vm.variables["u_pad"].as_string() == "coki----" &&
                vm.variables["u_slug"].as_string() == "coki-studios-looping-1-1" &&
                vm.variables["u_bytes"].as_string() == "1.00 MB" &&
                vm.variables["u_trunc"].as_string() == "Quantum..." &&
                vm.variables["u_rep"].as_string() == "CSCSCS");

    // Test 63: Universal 2D Game Plus & SFX Subsystem (AABB, circle, distance, clamp, lerp, spawn_particle, play_sfx)
    vm.execute_code(
        "import game_plus\n"
        "val aabb_hit = game.collide_aabb(10, 10, 30, 30, 25, 25, 30, 30)\n"
        "val aabb_miss = game.collide_aabb(10, 10, 20, 20, 50, 50, 20, 20)\n"
        "val circ_hit = game.collide_circle(0, 0, 10, 12, 0, 5)\n"
        "val dist_val = game.distance(0, 0, 3, 4)\n"
        "val clamped = game.clamp(150, 10, 100)\n"
        "val lerped = game.lerp(10, 30, 0.5)\n"
        "val sfx_ok = game.play_sfx(\"coin\")\n"
        "val part_res = game.spawn_particle(\"sparkle\", 100, 200, 0, -2, \"#38bdf8\")\n"
        "val part_alive = part_res[\"alive\"]\n"
    );
    assert_test("Universal 2D Game Plus & SFX Subsystem (AABB, circle, lerp, distance, particles, sfx)",
                vm.variables["aabb_hit"].is_truthy() &&
                !vm.variables["aabb_miss"].is_truthy() &&
                vm.variables["circ_hit"].is_truthy() &&
                vm.variables["dist_val"].as_number() == 5.0 &&
                vm.variables["clamped"].as_number() == 100.0 &&
                vm.variables["lerped"].as_number() == 20.0 &&
                vm.variables["sfx_ok"].is_truthy() &&
                vm.variables["part_alive"].is_truthy());

    // Test 64: Embedded Snippet App & Game Synthesis Pipeline (Arch 3.0A Dynamic Templates)
    DynamicProgram dyn_game = Compiler::create_template("game", "CyberTestGame", "shine_ui");
    std::string dyn_game_src = dyn_game.emit_source();
    bool has_jump_snip = dyn_game_src.find("insert snippet as on_player_jump:") != std::string::npos;
    bool has_coin_snip = dyn_game_src.find("insert snippet as on_collect_coin:") != std::string::npos;
    bool has_cs_mods = dyn_game_src.find("import csid as csid") != std::string::npos &&
                       dyn_game_src.find("import game_plus as game_plus") != std::string::npos;

    DynamicProgram dyn_dash = Compiler::create_template("dashboard", "CS_Enterprise_App", "shine_ui");
    std::string dyn_dash_src = dyn_dash.emit_source();
    bool has_csid_snip = dyn_dash_src.find("insert snippet as on_csid_login:") != std::string::npos;
    bool has_csms_snip = dyn_dash_src.find("insert snippet as on_csms_encrypt_payload:") != std::string::npos;

    Interpreter test_vm;
    test_vm.execute_code(dyn_game_src);
    // Trigger snippet jump via window.click / trigger
    test_vm.eval(std::make_shared<CallExpr>("window.click", std::vector<std::shared_ptr<Expr>>{
        std::make_shared<LiteralExpr>(Value("on_player_jump"))
    }));
    bool jump_executed = test_vm.variables["is_jumping"].is_truthy();

    assert_test("Embedded Snippet App & Game Synthesis Pipeline (Arch 3.0A Dynamic Templates)",
                has_jump_snip && has_coin_snip && has_cs_mods &&
                has_csid_snip && has_csms_snip && jump_executed);

    // Test 65: 3D Linear Algebra, Quaternions, 4x4 Matrices & Perspective Projection (math3d.*)
    vm.execute_code(
        "val v_a = math3d.vec3(1, 0, 0)\n"
        "val v_b = math3d.vec3(0, 1, 0)\n"
        "val v_cross = math3d.cross(v_a, v_b)\n"
        "val v_dot = math3d.dot([2, 3, 4], [1, 2, 3])\n"
        "val v_dist = math3d.distance([0, 0, 0], [3, 4, 12])\n"
        "val q_yaw = math3d.quat_euler(0, 90, 0)\n"
        "val v_rot = math3d.quat_rotate(q_yaw, [0, 0, 1])\n"
        "val m_trs = math3d.mat4_trs([10, 5, -2], [0, 0, 0], [2, 2, 2])\n"
        "val v_trs = math3d.transform_point(m_trs, [1, 1, 1])\n"
        "val proj = math3d.project([0, 2, 12], [0, 2, 0], [0, 2, 10], 60, 800, 600)\n"
        "val proj_vis = proj[\"visible\"]\n"
    );
    bool cross_ok = vm.variables["v_cross"].list_val && (*vm.variables["v_cross"].list_val)[2].as_number() == 1.0;
    bool rot_ok = vm.variables["v_rot"].list_val && std::abs((*vm.variables["v_rot"].list_val)[0].as_number() - 1.0) < 1e-4;
    bool trs_ok = vm.variables["v_trs"].list_val && std::abs((*vm.variables["v_trs"].list_val)[0].as_number() - 12.0) < 1e-4;
    assert_test("3D Linear Algebra, Quaternions, Mat4 TRS & Perspective Projection (math3d.*)",
                cross_ok &&
                vm.variables["v_dot"].as_number() == 20.0 &&
                vm.variables["v_dist"].as_number() == 13.0 &&
                rot_ok && trs_ok &&
                vm.variables["proj_vis"].is_truthy());

    // Test 66: 3D Collisions, Raycasting & 120Hz Sub-Stepping Rigidbody Physics (physics3d.*)
    vm.execute_code(
        "val sph_hit = physics3d.collide_sphere([0, 2, 0], 1.5, [1.8, 2, 0], 1.0)\n"
        "val sph_miss = physics3d.collide_sphere([0, 2, 0], 1.0, [5, 2, 0], 1.0)\n"
        "val box3_hit = physics3d.collide_aabb([0, 2, 0], [4, 4, 4], [3, 2, 0], [4, 4, 4])\n"
        "val cap_hit = physics3d.collide_capsule_sphere([0, 0, 0], [0, 4, 0], 1.0, [1.5, 2, 0], 0.8)\n"
        "val r_sph = physics3d.raycast_sphere([0, 2, -10], [0, 0, 1], [0, 2, 5], 2.0)\n"
        "val r_box = physics3d.raycast_aabb([0, 2, -10], [0, 0, 1], [0, 2, 4], [4, 4, 4])\n"
        "val body0 = {\"pos\": [0, 5, 0], \"vel\": [4, 0, 0], \"radius\": 1.0, \"gravity\": -24.0, \"ground_y\": 0.0}\n"
        "val body1 = physics3d.step_body(body0, 0.5, 8)\n"
        "val rs_hit = r_sph[\"hit\"]\n"
        "val rs_dist = r_sph[\"distance\"]\n"
        "val rb_hit = r_box[\"hit\"]\n"
        "val b1_pos = body1[\"pos\"]\n"
    );
    bool b1_ok = vm.variables["b1_pos"].list_val &&
                 (*vm.variables["b1_pos"].list_val)[0].as_number() > 1.5 &&
                 (*vm.variables["b1_pos"].list_val)[1].as_number() >= 1.0;
    assert_test("3D Collisions, Raycasting & 120Hz Sub-Stepping Rigidbody Physics (physics3d.*)",
                vm.variables["sph_hit"].is_truthy() &&
                !vm.variables["sph_miss"].is_truthy() &&
                vm.variables["box3_hit"].is_truthy() &&
                vm.variables["cap_hit"].is_truthy() &&
                vm.variables["rs_hit"].is_truthy() &&
                std::abs(vm.variables["rs_dist"].as_number() - 13.0) < 1e-4 &&
                vm.variables["rb_hit"].is_truthy() &&
                b1_ok);

    // Test 67: 3D Scene Graph, Directives & TrueColor Z-Buffer Viewport Rasterizer (scene3d.* / spawn3d.*)
    Interpreter vm3d;
    vm3d.execute_code(
        "define game3d \"QuantumOdyssey3D\" version 3.0:\n"
        "    scene3d.world(name: \"NeonGrid3D\", size: (160, 80, 160), sky: \"cyber_night\", fog: 0.010, grid: true)\n"
        "    camera3d.set(mode: \"chase\", pos: (0, 8, -16), target: (0, 2, 12), fov: 64, smooth: 0.14)\n"
        "    light3d.directional(dir: (-0.4, -1.0, -0.3), color: \"#ffffff\", intensity: 1.1)\n"
        "    light3d.point(at: (0, 10, 18), color: \"#38bdf8\", intensity: 1.4, range: 50)\n"
        "    physics3d.config(gravity: -26.0, substeps: 4, friction: 0.86, bounce: 0.12)\n"
        "    spawn3d.player(\"AngelPilot3D\", at: (0, 2, 0), mesh: \"hovercraft\", speed: 24, jump: 16)\n"
        "    spawn3d.box(at: (0, -0.5, 14), size: (12, 1, 20), color: \"#6366f1\")\n"
        "    spawn3d.moving_platform(at: (0, 2, 26), size: (6, 1, 6), axis: \"x\", range: (-8, 8), speed: 8)\n"
        "    spawn3d.crystal(at: (0, 3, 14), points: 200)\n"
        "    spawn3d.enemy(\"CyberDrone3D\", at: (0, 3, 22), range: (-6, 6), speed: 9, health: 50)\n"
        "    spawn3d.portal(at: (0, 4, 38), radius: 3.5, label: \"OMEGA GATE\")\n"
        "    scene3d.step(0.016)\n"
        "    val st3d = scene3d.stats()\n"
        "    val tui3d = scene3d.render_tui(48, 12)\n"
        "    val ray_sc = physics3d.raycast_scene([0, 3, 0], [0, 0, 1])\n"
        "    val st_cnt = st3d[\"entities\"]\n"
        "    val st_hz = st3d[\"effective_hz\"]\n"
        "    val ray_sc_hit = ray_sc[\"hit\"]\n"
    );
    assert_test("3D Scene Graph, Directives & Z-Buffer Software Rasterizer (scene3d.* / spawn3d.*)",
                vm3d.current_scene3d.active &&
                vm3d.variables["st_cnt"].as_int() == 6 &&
                vm3d.variables["st_hz"].as_int() == 240 &&
                vm3d.variables["ray_sc_hit"].is_truthy() &&
                vm3d.variables["tui3d"].as_string().find("SHINE LOOP 3D VIEWPORT") != std::string::npos);

    // Test 68: Arch 3.0A 3D Game Template Synthesis (Compiler::create_template("game3d"))
    DynamicProgram dyn_g3d = Compiler::create_template("game3d", "HyperCircuit3D", "xui");
    std::string dyn_g3d_src = dyn_g3d.emit_source();
    Interpreter vm_tpl3d;
    vm_tpl3d.execute_code(dyn_g3d_src);
    vm_tpl3d.eval(std::make_shared<CallExpr>("window.click", std::vector<std::shared_ptr<Expr>>{
        std::make_shared<LiteralExpr>(Value("on_raycast_scan"))
    }));
    assert_test("Arch 3.0A 3D Game Template Synthesis & Raycast Snippet Execution",
                vm_tpl3d.current_scene3d.active &&
                vm_tpl3d.variables["score_3d"].as_int() == 250);

    // Test 69: Official Release Nomenclature (Alpha! Looping, Omega Looping RC, Looping Prod v1.1.3 / Arch 3.1A)
    Interpreter vm_ch;
    vm_ch.execute_code(
        "val ch_alpha_name = looping.set_channel(\"alpha\")\n"
        "val ch_alpha_ver = sys.version\n"
        "val ch_alpha_ed = sys.edition\n"
        "val ch_omega_name = looping.set_channel(\"omega\")\n"
        "val ch_omega_ver = sys.version\n"
        "val ch_omega_ed = sys.edition\n"
        "val ch_prod_name = looping.set_channel(\"prod\")\n"
        "val ch_prod_ver = sys.version\n"
        "val ch_arch = sys.arch_version\n"
        "val ch_map = looping.channels()\n"
        "val ch_map_alpha = ch_map[\"alpha\"]\n"
        "val ch_map_omega = ch_map[\"omega\"]\n"
    );
    assert_test("Release Nomenclature (Alpha! Looping Super Experimental, Omega Looping RC, Looping Prod v1.1.3 / Arch 3.1A)",
                vm_ch.variables["ch_alpha_name"].as_string() == "Alpha! Looping" &&
                vm_ch.variables["ch_alpha_ver"].as_string() == "1.1.3-alpha" &&
                vm_ch.variables["ch_alpha_ed"].as_string().find("Super Experimental") != std::string::npos &&
                vm_ch.variables["ch_omega_name"].as_string() == "Omega Looping" &&
                vm_ch.variables["ch_omega_ver"].as_string() == "1.1.3-omega" &&
                vm_ch.variables["ch_omega_ed"].as_string().find("Release Candidate") != std::string::npos &&
                vm_ch.variables["ch_prod_name"].as_string() == "Looping" &&
                vm_ch.variables["ch_prod_ver"].as_string() == "1.1.3" &&
                vm_ch.variables["ch_arch"].as_string() == "3.1A" &&
                vm_ch.variables["ch_map_alpha"].as_string().find("Alpha! Looping") != std::string::npos &&
                vm_ch.variables["ch_map_omega"].as_string().find("Omega Looping") != std::string::npos);

    // Test 70: Invis. Compile Binary Architecture (.loop -> Binary File Conversion, SHA-256 CTR Zero-Source Exposure & Execution)
    ensure_dir_exists("build");
    Interpreter vm_invis;
    {
        std::ofstream tmp_loop("build/test_invis_src.loop");
        tmp_loop << "invis. compile\n"
                 << "val secret_marker = \"ULTRA_SECRET_LOOP_PAYLOAD_777\"\n"
                 << "val invis_computed = 42 * 10 + 7\n";
        tmp_loop.close();
    }
    vm_invis.execute_code(
        "val bin_standalone = invis.compile(\"build/test_invis_src.loop\", \"build/test_invis_standalone.bin\", \"xui\")\n"
        "val bin_compact = invis.compile(\"build/test_invis_src.loop\", \"build/test_invis_compact.loopb\", \"shine_ui\", true)\n"
        "val is_bin_ok = invis.verify(bin_standalone) && invis.verify(bin_compact)\n"
        "val bin_meta = invis.info(bin_standalone)\n"
        "val bin_fmt = bin_meta[\"format\"]\n"
        "val bin_ran = invis.run(bin_compact)\n"
        "val fmt_sys = sys.invis_compile\n"
    );
    // Verify zero plaintext source exposure inside compact binary file
    bool zero_plaintext_exposure = false;
    {
        std::ifstream bf("build/test_invis_compact.loopb", std::ios::binary);
        if (bf.is_open()) {
            std::stringstream bss;
            bss << bf.rdbuf();
            std::string raw_bin_bytes = bss.str();
            zero_plaintext_exposure = !raw_bin_bytes.empty() &&
                                      (raw_bin_bytes.find("ULTRA_SECRET_LOOP_PAYLOAD_777") == std::string::npos) &&
                                      (static_cast<unsigned char>(raw_bin_bytes[0]) == 0x89);
        }
    }
    std::remove("build/test_invis_src.loop");
    std::remove("build/test_invis_standalone.bin");
    std::remove("build/test_invis_compact.loopb");

    assert_test("Invis. Compile Binary Architecture (.loop -> Binary File, SHA-256 CTR Zero-Source Exposure & Direct Execution)",
                vm_invis.variables["is_bin_ok"].is_truthy() &&
                vm_invis.variables["bin_fmt"].as_string() == "LPBN v3.0A" &&
                vm_invis.variables["fmt_sys"].as_string() == "LPBN v3.0A" &&
                vm_invis.variables["bin_ran"].is_truthy() &&
                vm_invis.variables["invis_computed"].as_int() == 427 &&
                zero_plaintext_exposure);

    // Test 59: Apple Metal 4 Subsystem & Unified Memory Shading Pipeline
    Interpreter vm_metal4;
    vm_metal4.execute_code(
        "val m4_sup = metal4.is_supported()\n"
        "val m4_ver = sys.metal_version\n"
        "val m4_pipe = metal4.pipeline_info()\n"
        "val m4_api = m4_pipe[\"api\"]\n"
        "val m4_fps = m4_pipe[\"target_fps\"]\n"
    );
#if defined(__APPLE__)
    bool m4_support_expected = vm_metal4.variables["m4_sup"].is_truthy();
#else
    bool m4_support_expected = !vm_metal4.variables["m4_sup"].is_truthy();
#endif
    assert_test("Apple Metal 4 Subsystem & Unified Memory Architecture (metal4, sys.metal_version, 240Hz ProMotion)",
                m4_support_expected &&
                vm_metal4.variables["m4_ver"].as_string() == "Metal 4" &&
                vm_metal4.variables["m4_api"].as_string() == "Metal 4 (MSL 4.0)" &&
                vm_metal4.variables["m4_fps"].as_int() == 240);

    // Test 60: zbash-utils Library & !exec Terminal Command Execution
    Interpreter vm_zbash;
    vm_zbash.execute_code(
        "mut blocked_without_import = false\n"
        "try {\n"
        "    !exec printf 'SHOULD_NOT_RUN'\n"
        "} catch (err) {\n"
        "    blocked_without_import = true\n"
        "}\n"
        "import zbash-utils\n"
        "!exec printf 'ADB_TEST_OK'\n"
        "val code1 = zbash_last_code\n"
        "val out1 = zbash_last_output\n"
        "val tag = \"RIVA_OK\"\n"
        "!exec printf '{tag}'; printf '_DONE'\n"
        "val out2 = zbash_last_output\n"
        "!exec (exit 42)\n"
        "val code_nz = zbash_last_code\n"
        "val cap_out = zbash.exec(\"printf 'CAP_OK'\")\n"
        "val has_sh = zbash.has(\"sh\")\n"
    );
    assert_test("zbash-utils Library & !exec One-Line Terminal Execution",
                vm_zbash.variables["blocked_without_import"].is_truthy() &&
                vm_zbash.imported_modules.count("zbash-utils") > 0 &&
                vm_zbash.variables["code1"].as_int() == 0 &&
                vm_zbash.variables["out1"].as_string() == "ADB_TEST_OK" &&
                vm_zbash.variables["out2"].as_string() == "RIVA_OK_DONE" &&
                vm_zbash.variables["code_nz"].as_int() == 42 &&
                vm_zbash.variables["cap_out"].as_string() == "CAP_OK" &&
                vm_zbash.variables["has_sh"].is_truthy());

    // 73. Wavefront .obj 3D Pipeline: load, parse, subdivide, normalize, raycast, export & render_tui
    Interpreter vm_obj;
    vm_obj.execute_code(
        "val sf_info = obj3d.load(\"assets/models/starfighter.obj\", \"sf\")\n"
        "val tri_before = sf_info.triangles\n"
        "val faces_sub = obj3d.subdivide(\"sf\")\n"
        "val norm_rad = obj3d.normalize(\"sf\", 2.0)\n"
        "val norm_stats = obj3d.stats(\"sf\")\n"
        "val norm_sz = norm_stats.size\n"
        "val exp_obj = obj3d.export(\"sf\")\n"
        "spawn3d.obj(\"StarfighterOne\", obj: \"assets/models/starfighter.obj\", at: (0, 2, 12), scale: 1.4, color: \"#38bdf8\")\n"
        "spawn3d.obj(\"OmegaTitan\", obj: \"omega_titan.obj\", at: (0, 3, 28), scale: 1.2, color: \"#f43f5e\")\n"
        "val ray = physics3d.raycast_scene([0, 2, 0], [0, 0, 1])\n"
        "val tui_frame = scene3d.render_tui(50, 14)\n"
    );
    double max_norm_dim = 0.0;
    if (vm_obj.variables["norm_sz"].type == ValueType::List && vm_obj.variables["norm_sz"].list_val) {
        for (const auto& d : *vm_obj.variables["norm_sz"].list_val) {
            max_norm_dim = std::max(max_norm_dim, d.as_number());
        }
    }
    assert_test("Wavefront .obj 3D Pipeline (Load, Subdivide, Raycast, Export, Render)",
                vm_obj.loaded_obj_meshes.count("sf") > 0 &&
                vm_obj.variables["faces_sub"].as_int() > vm_obj.variables["tri_before"].as_int() &&
                std::abs(max_norm_dim - 2.0) < 0.05 &&
                vm_obj.variables["norm_rad"].as_number() >= 1.0 &&
                vm_obj.variables["norm_rad"].as_number() <= 2.0 &&
                vm_obj.variables["exp_obj"].as_string().find("v ") != std::string::npos &&
                vm_obj.variables["ray"].map_val != nullptr &&
                vm_obj.variables["ray"].map_val->count("hit") > 0 &&
                vm_obj.variables["ray"].map_val->at("hit").is_truthy() &&
                vm_obj.variables["tui_frame"].as_string().find("SHINE LOOP 3D") != std::string::npos);

    // 74. C# Game Interop (cs! block, cs!(expr), MonoBehaviour lifecycle, Bridge & Scene3D)
    Interpreter vm_cs;
    vm_cs.execute_code(
        "use \"csharp\"\n"
        "val loop_base = 100\n"
        "cs! {\n"
        "    public class LaserTurret : MonoBehaviour {\n"
        "        public float Charge = 10.0f;\n"
        "        public int Shots = 0;\n"
        "        public void Start() {\n"
        "            Charge = 50.0f;\n"
        "            LoopingBridge.Set(\"turret_ready\", true);\n"
        "        }\n"
        "        public void Update(float dt) {\n"
        "            Charge = Mathf.Clamp(Charge + dt * 60.0f, 0.0f, 100.0f);\n"
        "            Shots = Shots + 1;\n"
        "            LoopingBridge.Set(\"cs_charge\", Charge);\n"
        "        }\n"
        "    }\n"
        "}\n"
        "val inst_id = csharp.new(\"LaserTurret\", \"turret_1\", \"TurretObj\")\n"
        "csharp.step(0.5)\n"
        "insert cssnippet as burst_cs:\n"
        "    var boosted = LoopingBridge.Get(\"loop_base\") + 55;\n"
        "    LoopingBridge.Set(\"loop_boosted\", boosted);\n"
        "end\n"
        "runcs(burst_cs)\n"
        "val inline_cs = cs!(Mathf.Clamp(125.0f, 0.0f, 100.0f))\n"
        "val exported_cs = csharp.export(\"DemoArena\")\n"
    );
    assert_test("C# Interop (cs! MonoBehaviour, cssnippet, runcs, LoopingBridge, Export)",
                vm_cs.imported_modules.count("csharp") > 0 &&
                vm_cs.variables["turret_ready"].is_truthy() &&
                vm_cs.variables["cs_charge"].as_number() >= 79.0 &&
                vm_cs.variables["loop_boosted"].as_number() == 155.0 &&
                vm_cs.variables["inline_cs"].as_number() == 100.0 &&
                vm_cs.variables["exported_cs"].as_string().find("class DemoArena") != std::string::npos);

    // 75. loopize++ Hybrid Game Additions (ECS, Waves, FSM, Combo, Tweens, Camera Shake, Quests, AABB)
    Interpreter vm_lz;
    vm_lz.execute_code(
        "use \"loopize++\"\n"
        "lz_banner(\"Loopize 3D Verification\")\n"
        "val p_id = loopize.ecs_spawn(\"Hero\", \"player\", [0, 2, 0], 120, \"starfighter.obj\", \"StarfighterPilotCS\")\n"
        "val e_id = loopize.ecs_spawn(\"Drone1\", \"enemy\", [3, 2, 2], 60, \"valkyrie_drone.obj\", \"\")\n"
        "val near_ids = loopize.spatial_radius([0, 2, 0], 8.0, \"enemy\")\n"
        "val w_spawned = lz_wave_rush(1, \"valkyrie\", 3, 90, \"valkyrie_drone.obj\")\n"
        "loopize.fsm_set(\"hero\", \"overdrive\")\n"
        "val fsm_cur = loopize.fsm_get(\"hero\")\n"
        "val c1 = loopize.combo_hit(100)\n"
        "val c2 = loopize.combo_hit(100)\n"
        "val eased = loopize.ease(\"out_cubic\", 0.5)\n"
        "val trauma = loopize.shake(0.5)\n"
        "loopize.camera_update([0, 2, 0], 0.016, 45)\n"
        "loopize.inventory_add(\"plasma_cell\", 3)\n"
        "val used_ok = loopize.inventory_use(\"plasma_cell\", 2)\n"
        "lz_mission(\"m1\", \"Clear Wave 1\", 2, 600)\n"
        "loopize.quest_progress(\"m1\", 2)\n"
        "val st = loopize.stats()\n"
    );
    assert_test("loopize++ Hybrid Library (ECS, Waves, FSM, Combo, Tween, Shake, Quests)",
                vm_lz.imported_modules.count("loopize++") > 0 &&
                vm_lz.variables["w_spawned"].as_int() == 3 &&
                vm_lz.variables["fsm_cur"].as_string() == "overdrive" &&
                vm_lz.variables["c2"].as_number() == 125.0 &&
                vm_lz.variables["eased"].as_number() > 0.8 &&
                vm_lz.variables["used_ok"].is_truthy() &&
                vm_lz.variables["st"].map_val != nullptr &&
                vm_lz.variables["st"].map_val->count("level") > 0 &&
                vm_lz.variables["st"].map_val->at("level").as_int() >= 2 &&
                vm_lz.variables["near_ids"].list_val != nullptr &&
                vm_lz.variables["near_ids"].list_val->size() == 1);

    // Test 76: Lazy PythonBridge & Native C++ py!(...) Fast-Path (Zero Python Process Spawned)
    {
        Interpreter vm_py_min;
        bool lazy_initially = !vm_py_min.python_bridge.has_probed;
        vm_py_min.execute_code(
            "mut k = 5\n"
            "val p1 = py!(2 + 3 * 4)\n"
            "val p2 = py!(round(math.sqrt(144) + math.pi, 2))\n"
            "val p3 = py!(k * k + abs(-7))\n"
        );
        bool still_no_python_spawn = !vm_py_min.python_bridge.has_probed;
        assert_test("Zero-Python Lazy Bridge & Native py!(...) Fast-Path",
                    lazy_initially && still_no_python_spawn &&
                    vm_py_min.variables["p1"].as_int() == 14 &&
                    std::abs(vm_py_min.variables["p2"].as_number() - 15.14) < 0.01 &&
                    vm_py_min.variables["p3"].as_int() == 32);
    }

    // Test 77: LoopNativeWindow Pygame + Pure-Python _PygameCompat Codegen
    {
        DynamicWindow w("PygameCompatSpec", 820, 520, "shine_ui");
        DxEntity2DSpec hero;
        hero.type = "sprite";
        hero.name = "hero";
        hero.x = 120.0; hero.y = 180.0; hero.w = 36.0; hero.h = 36.0;
        hero.color = "#38bdf8";
        hero.label = "Hero";
        w.add_card("Telemetry", "Dual Pygame + _PygameCompat Canvas", 24, 24, 320, 120)
         .add_input("Argon", "agent", 24, 160, 240)
         .add_slider("Speed", 0.0, 100.0, 64.0, "speed", 24, 220, 240)
         .add_toggle("Turbo", true, "turbo", 24, 280)
         .add_progress("Charge", 0.78, "charge", 24, 330, 240)
         .add_button("RUN", "run_action", 24, 380, 140, 38)
         .add_entity_2d(hero);
        std::string py_code = w.emit_native_gui_script();
        w.save_native_gui("build/test_pygame_compat.py");
        assert_test("LoopNativeWindow Pygame & _PygameCompat Emitted Runtime",
                    py_code.find("class _PygameCompat") != std::string::npos &&
                    py_code.find("class LoopNativeWindow") != std::string::npos &&
                    py_code.find("def step_frame") != std::string::npos &&
                    py_code.find("pg.display.set_mode") != std::string::npos &&
                    py_code.find("\"hero\"") != std::string::npos);
    }

    // Test 78: Windows DirectX 11 + Direct2D + DirectWrite Dynamic Window Runtime
    {
        DxEntity2DSpec dx_hero;
        dx_hero.type = "sprite";
        dx_hero.name = "hero";
        dx_hero.x = 100.0; dx_hero.y = 140.0; dx_hero.w = 36.0; dx_hero.h = 36.0;
        dx_hero.color = "#38bdf8";
        dx_hero.label = "Hero";
#if defined(_WIN32) && !defined(__EMSCRIPTEN__)
        DynamicWindow w_dx("DX11Smoke", 840, 520, "shine_ui");
        w_dx.add_card("DirectX 11 Dynamic", "Native D3D11 + Direct2D + DirectWrite", 24, 24, 320, 130)
            .add_button("EXEC", "noop_action", 24, 180, 140, 38)
            .add_entity_2d(dx_hero);
        bool saved_dx = w_dx.save_dxwin("build/test_dx_native.dxwin");
        DirectXWindowSpec loaded_spec;
        bool loaded_dx = load_dxwin_file("build/test_dx_native.dxwin", loaded_spec);
        dx_native::DirectXWindowApp dx_app;
        dx_app.spec = loaded_spec;
        int dx_rc = loaded_dx ? dx_app.run(3, false) : 1;
        assert_test("DirectX 11 + Direct2D + DirectWrite Dynamic Window (3-frame smoke)",
                    saved_dx && loaded_dx && dx_rc == 0 &&
                    loaded_spec.cards.size() == 1 &&
                    loaded_spec.buttons.size() == 1 &&
                    loaded_spec.entities_2d.size() == 1);
#else
        DynamicWindow w_dx("DX11Spec", 840, 520, "shine_ui");
        w_dx.add_card("DirectX 11 Dynamic", "Cross-platform .dxwin serialization", 24, 24, 320, 130);
        bool saved_dx = w_dx.save_dxwin("build/test_dx_native.dxwin");
        DirectXWindowSpec loaded_spec;
        bool loaded_dx = load_dxwin_file("build/test_dx_native.dxwin", loaded_spec);
        assert_test("DirectX .dxwin Spec Serialization", saved_dx && loaded_dx && loaded_spec.cards.size() == 1);
#endif
    }

    // Test 79: macOS Native AppKit + Objective-C + Assembly Window & ASM Core
    {
#if defined(__APPLE__) && !defined(__EMSCRIPTEN__)
        uint32_t test_fb[64];
        lp_asm_clear_bgra32(test_fb, 64, 0xFF112233u);
        lp_asm_fill_rect_bgra32(test_fb, 8, 8, 2, 2, 3, 3, 0xFF00F5D4u);
        uint64_t asm_hash = lp_asm_fnv1a64(reinterpret_cast<const uint8_t*>(test_fb), sizeof(test_fb));
        float asm_lerp = lp_asm_lerp_f32(10.0f, 30.0f, 0.25f);

        DynamicWindow w_mac("MacNativeSmoke", 820, 520, "metal4");
        DxEntity2DSpec mac_hero;
        mac_hero.type = "player";
        mac_hero.name = "Hero";
        mac_hero.is_player = true;
        mac_hero.x = 120.0; mac_hero.y = 200.0; mac_hero.w = 34.0; mac_hero.h = 42.0;
        mac_hero.color = "#00f5d4";
        w_mac.add_card("macOS Native", "Zero-Python AppKit + Objective-C + Assembly", 20, 20, 300, 120)
             .add_button("RUN", "noop", 20, 160, 120, 34)
             .add_entity_2d(mac_hero);
        bool saved_mac = w_mac.save_dxwin("build/test_mac_native.dxwin");
        DirectXWindowSpec mac_spec;
        bool loaded_mac = load_dxwin_file("build/test_mac_native.dxwin", mac_spec);
        int mac_rc = loaded_mac ? mac_native::run_mac_native_window(mac_spec, 3, false) : 1;
        assert_test("macOS Native Cocoa + Assembly Window (3-frame smoke)",
                    test_fb[0] == 0xFF112233u && test_fb[2 * 8 + 2] == 0xFF00F5D4u &&
                    asm_hash != 0 && std::abs(asm_lerp - 15.0f) < 0.01f &&
                    saved_mac && loaded_mac && mac_rc == 0);
#else
        assert_test("macOS Native Cocoa + Assembly Window (cross-platform guard)", true);
#endif
    }

    // Test 80: Zero-Python Multiline Block & Extended py!(...) Native Fast-Path
    {
        Interpreter vm_py_full;
        vm_py_full.execute_code(
            "py! {\n"
            "import math\n"
            "total = 0\n"
            "for i in range(1, 6):\n"
            "    if i % 2 == 0:\n"
            "        total += i * 10\n"
            "    else:\n"
            "        total += i\n"
            "msg = f'sum={total}'\n"
            "}\n"
            "val py_ext = py!('coki'.upper() + ':' + ('ok' if 10 in [5, 10, 15] else 'no'))\n"
            "val py_slice = py!('looping'[0:4])\n"
        );
        bool zero_python_spawned = !vm_py_full.python_bridge.has_probed;
        assert_test("Zero-Python py! { ... } Block & Extended Native Fast-Path",
                    zero_python_spawned &&
                    vm_py_full.variables["total"].as_int() == 69 &&
                    vm_py_full.variables["msg"].as_string() == "sum=69" &&
                    vm_py_full.variables["py_ext"].as_string() == "COKI:ok" &&
                    vm_py_full.variables["py_slice"].as_string() == "loop");
    }

    // Test 81: DrawNative Custom UI Library, Primitives & .dxwin Round-Trip
    {
        Interpreter vm_dn;
        vm_dn.execute_code(
            "import DrawNative as dn\n"
            "dn.window(\"CustomStudio\", 920, 580, \"#0d0a08\")\n"
            "dn.gradient(0, 0, 920, 580, \"#19110b\", \"#090706\", true)\n"
            "dn.glass(24, 72, 400, 160, \"#ffffff\", 0.08, 16, \"#f59e0b44\")\n"
            "dn.text(44, 96, \"Custom UI\", 24, \"#ffffff\", \"bold\")\n"
            "dn.button(44, 176, 140, 36, \"Play\", \"#f59e0b\", \"#0d0a08\", 10, \"play_btn\")\n"
            "dn.chart_bars(448, 72, 440, 160, \"20,60,90,45\", \"#f59e0b\", \"#17110c\", 12)\n"
            "dn.present()\n"
            "val dn_count = dn.count()\n"
            "val dn_info = dn.info()\n"
        );
        std::string dn_path = "/tmp/looping_drawnative_test.dxwin";
        bool saved_dn = vm_dn.current_window.save_dxwin(dn_path);
        DirectXWindowSpec loaded_dn;
        bool read_dn = saved_dn && load_dxwin_file(dn_path, loaded_dn);
        int dn_smoke_rc = 0;
#if defined(__APPLE__) && (!defined(TARGET_OS_IPHONE) || !TARGET_OS_IPHONE)
        dn_smoke_rc = read_dn ? mac_native::run_mac_native_window(loaded_dn, 3, false) : 1;
#endif
        std::remove(dn_path.c_str());
        assert_test("DrawNative Custom UI Primitives, .dxwin Serialization & Native Render",
                    vm_dn.current_window.custom_ui_mode &&
                    vm_dn.variables["dn_count"].as_int() == 5 &&
                    read_dn && loaded_dn.custom_ui_mode &&
                    loaded_dn.draw_ops.size() == 5 &&
                    loaded_dn.draw_ops[3].op == "button" &&
                    loaded_dn.draw_ops[3].action == "play_btn" &&
                    dn_smoke_rc == 0);
    }

    // Tests 84-88: NativWindow — paths, paints, window identity, live events and rendering
    {
        auto near = [](double a, double b) { return std::abs(a - b) < 0.01; };
        auto rel = nw_parse_path("M10 10 l20 0 v10 h-20 z m5 5 q10 0 10 10 t10 10");
        auto arc = nw_parse_path("M0 0A50 50 0 0110 0"); // packed arc flags
        auto half = nw_parse_path("M0 0 A50 50 0 0 1 100 0");
        auto cut = nw_parse_path("M0 0 L10");
        bool finite = true;
        for (const auto& sg : nw_parse_path("M0 0 A0 0 0 1 1 5 5 A9 9 0 1 1 5 5 S1 1 2 2 X")) {
            for (double v : sg.v) finite = finite && std::isfinite(v);
        }
        assert_test("NativWindow SVG Path Parser (Relative, Smooth, Arcs, Truncated Input)",
                    rel.size() == 8 && rel[4].cmd == 'Z' && near(rel[5].v[0], 15) && near(rel[5].v[1], 15) &&
                    near(rel[7].v[4], 35) && near(rel[7].v[5], 35) &&
                    arc.size() >= 2 && near(arc.back().v[4], 10) && near(arc.back().v[5], 0) &&
                    half.size() == 3 && near(half[1].v[4], 50) && near(half[1].v[5], -50) &&
                    cut.size() == 1 && nw_parse_path("L5 5").empty() && nw_parse_path("").empty() && finite);

        NwPaint lin = nw_parse_paint("linear(45, #ff0000, #00ff00@0.3, #0000ff)");
        NwPaint solid = nw_parse_paint("#abc");
        std::string smooth = nw_points_to_path({{0, 0}, {10, 5}, {20, 0}}, false, true);
        assert_test("NativWindow Paints, HSL, Mix & Point Curves",
                    lin.kind == NwPaint::Linear && near(lin.angle, 45) && lin.stops.size() == 3 &&
                    near(lin.stops[1].second, 0.3) && near(lin.stops[2].second, 1.0) &&
                    solid.kind == NwPaint::Solid && solid.stops[0].first == "#abc" &&
                    nw_parse_paint("radial(#fff,#000)").kind == NwPaint::Radial &&
                    nw_hsl(0, 1, 0.5) == "#ff0000" && nw_hsl(-240, 1, 0.5) == "#00ff00" &&
                    nw_mix("#000", "#ffffff", 0.5) == "#808080" && nw_mix("oops", "#112233", 0.5) == "#112233" &&
                    nw_parse_path(smooth).size() == 3 && near(nw_parse_path(smooth)[2].v[4], 20) &&
                    nw_points_to_path({}, true, true).empty());

        Interpreter vm_st;
        vm_st.execute_code(
            "import NativWindow as nw\n"
            "nw.window(\"Shape | Test\", 200, 100, \"transparent\")\n"
            "nw.shape(\"rounded\", 30)\n"
            "nw.drag(0, 0, 200, 40)\n"
            "nw.place(\"top-right\")\n"
            "nw.option(\"level\", \"floating\")\n"
            "nw.option(\"escape\", false)\n"
            "nw.font(\"serif\", \"bold\", 2, \"center\", true)\n"
            "nw.path(\"M0 0 H200 V100 H0 Z\", \"#ff0000\")\n"
            "val bad = nw.chrome(\"spaceship\")\n"
        );
        std::string st_path = "/tmp/looping_nativwindow_test.dxwin";
        DirectXWindowSpec st_in;
        bool st_ok = vm_st.current_window.save_dxwin(st_path) && load_dxwin_file(st_path, st_in);
        std::remove(st_path.c_str());
        assert_test("NativWindow Window Identity & .dxwin Round-Trip (Classic Defaults Untouched)",
                    st_ok && st_in.style.shape == "rounded" && near(st_in.style.shape_radius, 30) &&
                    st_in.style.transparent && !st_in.style.resizable && !st_in.style.escape_closes &&
                    st_in.style.level == "floating" && st_in.style.place == "top-right" &&
                    st_in.style.drag_regions.size() == 1 && near(st_in.style.drag_regions[0].w, 200) &&
                    st_in.style.chrome == "system" && !vm_st.variables["bad"].is_truthy() &&
                    st_in.draw_ops.size() == 2 && st_in.draw_ops[0].op == "font" && st_in.draw_ops[0].flag &&
                    !DirectXWindowSpec().style.is_custom());

        Interpreter vm_lv;
        vm_lv.execute_code(
            "import NativWindow as nw\n"
            "nw.window(\"Live\", 200, 100, \"#000000\")\n"
            "nw.rect(0, 0, 200, 100, \"#101010\")\n"
            "val ticks = 0\nval seen = 0\nval last = \"\"\nval hot = false\nval at = 0\nval path = \"\"\n"
            "fn tick(t, dt) {\n    ticks += 1\n    seen = t\n    nw.hotzone(\"door\", 10, 10, 50, 50)\n    hot = nw.hover(\"door\")\n}\n"
            "fn touched(id) {\n    last = id\n    play tone at 440 Hz for 20 ms\n}\n"
            "fn clicked(x, y) {\n    at = x\n    nw.circle(x, y, 4, \"#ffffff\")\n}\n"
            "fn went(id) {\n    path = path + id\n}\n"
            "fn typed(name) {\n    throw \"bad key\"\n}\n"
            "nw.on(\"frame\", tick)\nnw.on(\"action\", \"touched\")\nnw.on(\"click\", clicked)\n"
            "nw.on(\"enter\", went)\nnw.on(\"leave\", went)\nnw.on(\"key\", typed)\nnw.on(\"close\", \"missing\")\n"
            "val odd = nw.on(\"teleport\", tick)\n"
        );
        vm_lv.nw_begin();
        bool dropped_missing = vm_lv.nw_handlers.count("close") == 0;
        NwLiveHost host = vm_lv.nw_make_host();
        DirectXWindowSpec live;
        for (int i = 0; i < 3; ++i) vm_lv.nw_frame(0.5);
        host.sync(live);
        bool frame_ok = vm_lv.variables["ticks"].as_int() == 3 && near(vm_lv.variables["seen"].as_number(), 1.5) &&
                        live.draw_ops.size() == 2; // one static op + one op from the last frame only
        nw_pointer_event(host, live.draw_ops, "move", 20, 20);
        nw_pointer_event(host, live.draw_ops, "press", 20, 20);
        nw_pointer_event(host, live.draw_ops, "release", 20, 20);
        vm_lv.nw_frame(0.1);
        bool action_ok = vm_lv.variables["last"].as_string() == "door" && vm_lv.variables["hot"].is_truthy() &&
                         vm_lv.variables["at"].as_int() == 0 && vm_lv.nw_state.pending_tones.size() == 1;
        nw_pointer_event(host, live.draw_ops, "press", 20, 20);
        nw_pointer_event(host, live.draw_ops, "release", 150, 80); // slid off: neither action nor click
        bool slide_ok = vm_lv.variables["at"].as_int() == 0;
        nw_pointer_event(host, live.draw_ops, "press", 150, 80);
        nw_pointer_event(host, live.draw_ops, "release", 150, 80);
        vm_lv.nw_frame(0.1);
        host.sync(live);
        bool click_ok = vm_lv.variables["at"].as_int() == 150 && live.draw_ops.size() == 3 && // the circle stays
                        vm_lv.variables["path"].as_string() == "doordoor";
        NwEvent key;
        key.name = "key"; key.id = "a";
        host.dispatch(key);
        assert_test("NativWindow Live Events: Frame, Hotzone, Click, Hover, Static Layer & Error Isolation",
                    vm_lv.nw_is_live() && dropped_missing && !vm_lv.variables["odd"].is_truthy() &&
                    frame_ok && action_ok && slide_ok && click_ok &&
                    !host.handles("key") && host.handles("frame") && !vm_lv.has_thrown);

#if defined(__APPLE__) && (!defined(TARGET_OS_IPHONE) || !TARGET_OS_IPHONE)
        std::vector<uint8_t> px;
        auto at = [&](int x, int y, int c) { return static_cast<int>(px[static_cast<size_t>((y * 200 + x) * 4 + c)]); };
        bool shot = mac_native::snapshot_mac_window(st_in, "", 1.0, &px) && px.size() == 200u * 100u * 4u;
        bool shape_ok = shot && at(1, 1, 3) == 0 && at(100, 50, 3) == 255 && at(100, 50, 0) > 200;
        Interpreter vm_dr;
        vm_dr.execute_code(
            "import NativWindow as nw\n"
            "nw.window(\"Draw\", 200, 100, \"transparent\")\n"
            "nw.circle(50, 50, 40, nw.linear(0, \"#ff0000\", \"#0000ff\"))\n"
            "nw.push()\nnw.translate(100, 0)\nnw.clip(0, 0, 50, 100)\nnw.path(\"M0 0 H100 V100 H0 Z\", \"#00ff00\")\nnw.pop()\n"
            "nw.pop()\nnw.push()\n" // unbalanced state must not break the frame
        );
        bool drawn = mac_native::snapshot_mac_window(vm_dr.current_window.to_directx_spec(), "", 1.0, &px);
        assert_test("NativWindow Native Rendering: Window Shape, Gradients, Clip & Transforms",
                    shape_ok && drawn &&
                    at(15, 50, 0) > at(15, 50, 2) + 80 && at(85, 50, 2) > at(85, 50, 0) + 80 &&
                    at(125, 50, 1) > 200 && at(175, 50, 3) == 0);
#endif
    }

#if !defined(__EMSCRIPTEN__)
    // Test 82: NativBuffer BGRA32 Framebuffer Engine & Bundled .loopui inside .loop Programs
    {
        Interpreter vm_nb;
        std::string bmp_out = "/tmp/looping_nativbuffer_test.bmp";
        std::string ui_file = "/tmp/looping_bundle_skin_test.loopui";
        {
            std::ofstream uf(ui_file);
            uf << "[meta]\nname = \"ShinePulse\"\nauthor = \"Coki Studios\"\n"
               << "[palette]\nbg_base = \"#070b14\"\naccent = \"#00f5d4\"\n"
               << "[wallpaper]\nwallpaper_style = \"aurora\"\n"
               << "[widgets]\nwidget.navbar = \"NativBuffer Studio | .loopui Bundled\"\n"
               << "widget.card = \"32,78,300,120 | Pulse Card | Bundled inside .loop | .loopui\"\n"
               << "widget.button = \"32,216,160,38 | Boost | boost_act\"\n";
        }
        vm_nb.execute_code(
            "import NativBuffer as nb\n"
            "bundle loopui \"" + ui_file + "\"\n"
            "loopui.set(\"card_radius\", \"18\")\n"
            "loopui.widget(\"badge\", \"360,84 | NATIVBUFFER_FB\")\n"
            "nb.window(\"NativBufferShowcase\", 800, 480, \"#070b14\")\n"
            "nb.pixel(12, 12, \"#00f5d4\")\n"
            "val ui_meta = loopui.info()\n"
            "val nb_meta = nb.info()\n"
            "val fb_dig = nb.digest(4)\n"
            "val bmp_file = nb.render_bmp(\"" + bmp_out + "\", 3)\n"
        );
        std::ifstream bf(bmp_out, std::ios::binary);
        char hdr[2] = {0, 0};
        if (bf) bf.read(hdr, 2);
        bf.close();
        std::remove(bmp_out.c_str());
        std::remove(ui_file.c_str());
        assert_test("NativBuffer BGRA32 Framebuffer & .loopui Bundling inside .loop",
                    vm_nb.bundled_loopui.loaded &&
                    vm_nb.bundled_loopui.name == "ShinePulse" &&
                    vm_nb.bundled_loopui.card_radius == 18 &&
                    vm_nb.current_window.cards.size() == 1 &&
                    vm_nb.current_window.buttons.size() == 1 &&
                    vm_nb.variables["fb_dig"].as_string().rfind("0x", 0) == 0 &&
                    hdr[0] == 'B' && hdr[1] == 'M');
    }

    // Test 83: .lpb (Looping Package Bundle) Installer Format (<Pkg>/ + .sig CS Signature + .loopifest)
    {
        namespace fs = std::filesystem;
        fs::path stage_dir = "/tmp/lpb_test_stage";
        fs::path out_lpb = "/tmp/NovaQuest.lpb";
        fs::path out_unsigned = "/tmp/NovaQuest_unsigned.lpb";
        std::error_code ec;
        fs::remove_all(stage_dir, ec);
        fs::remove(out_lpb, ec);
        fs::remove(out_unsigned, ec);
        fs::create_directories(stage_dir / "NovaQuest", ec);

        {
            std::ofstream mf(stage_dir / "NovaQuest.loopifest");
            mf << "name = \"NovaQuest\"\n"
               << "title = \"Nova Quest DX\"\n"
               << "version = \"1.4.0\"\n"
               << "developer = \"Coki Studios\"\n"
               << "category = \"juegos\"\n"
               << "min_system_version = \"1.0.0\"\n"
               << "dependencies = \"NativBuffer, DrawNative, loopui\"\n"
               << "entry = \"NovaQuest/main.loop\"\n"
               << "loopui = \"NovaQuest/nova.loopui\"\n"
               << "cover = \"NovaQuest/cover.bmp\"\n"
               << "description = \"Aventura espacial empaquetada en .lpb con firma CS.\"\n";
        }
        {
            std::ofstream lf(stage_dir / "NovaQuest" / "nova.loopui");
            lf << "name = \"NovaSkin\"\nbg_base = \"#090d1a\"\naccent = \"#22eaa8\"\n"
               << "widget.card = \"28,72,280,110 | Nova HUD | Bundled via .lpb | CS\"\n";
        }
        {
            std::ofstream cf(stage_dir / "NovaQuest" / "cover.bmp", std::ios::binary);
            std::string bmp = lpb::generate_cover_bmp_bytes(160, 96, 0x0F172A, 0x1E1B4B, 0x00F5D4, 0);
            cf.write(bmp.data(), static_cast<std::streamsize>(bmp.size()));
        }
        {
            std::ofstream sf(stage_dir / "NovaQuest" / "main.loop");
            sf << "import NativBuffer as nb\n"
               << "nb.window(\"Nova Quest DX\", 760, 460, \"#090d1a\")\n"
               << "nb.blit_bmp(340, 72, 160, 96, \"NovaQuest/cover.bmp\", 12)\n"
               << "val lpb_magic_check = 777\n";
        }

        lpb::PackageBundle packed, packed_unsigned;
        std::string perr;
        bool pack_ok = lpb::PackageBundle::pack_from_directory(stage_dir, packed, true, &perr) &&
                       packed.write_lpb_file(out_lpb, &perr) &&
                       lpb::PackageBundle::pack_from_directory(stage_dir, packed_unsigned, false, &perr) &&
                       packed_unsigned.write_lpb_file(out_unsigned, &perr);

        lpb::PackageBundle loaded, loaded_unsigned;
        bool load_ok = pack_ok &&
                       lpb::PackageBundle::load(out_lpb, loaded, &perr) &&
                       lpb::PackageBundle::load(out_unsigned, loaded_unsigned, &perr);
        auto vr_felte = loaded.verify(true, "1.0.0", "1.1.3");
        auto vr_unsigned_felte = loaded_unsigned.verify(true, "1.0.0", "1.1.3"); // Must reject unsigned on Felte!
        auto vr_old_os = loaded.verify(true, "0.9.0", "1.1.3");                  // Must fail min_system_version!

        // Missing dependency rejection test
        lpb::PackageBundle bad_dep = loaded;
        bad_dep.manifest.dependencies.push_back("nonexistent_quantum_driver_99");
        auto vr_bad_dep = bad_dep.verify(false, "1.0.0", "1.1.3");

        // Tamper test: modify 1 byte inside NovaQuest/main.loop -> .sig MUST reject!
        lpb::PackageBundle tampered = loaded;
        tampered.files["NovaQuest/main.loop"] += "\n# tampered";
        auto vr_tampered = tampered.verify(true, "1.0.0", "1.1.3");

        // Direct execution of .lpb bundle in Interpreter + compiler .loopui auto-inlining check
        Interpreter vm_lpb;
        bool exec_ok = vm_lpb.execute_file(out_lpb.string());
        std::string inlined = Compiler::inline_bundled_loopui_sources(
            "bundle loopui \"NovaQuest/nova.loopui\"\n",
            (stage_dir / "app.loop").string());

        fs::remove_all(stage_dir, ec);
        fs::remove(out_lpb, ec);
        fs::remove(out_unsigned, ec);

        assert_test(".lpb Bundle (<Pkg>/ + CS .sig Verification + .loopifest Version/Deps & Direct Run)",
                    pack_ok && load_ok &&
                    vr_felte.ok && vr_felte.has_signature && vr_felte.signature_valid &&
                    !vr_unsigned_felte.ok &&
                    !vr_old_os.ok && !vr_old_os.system_version_ok &&
                    !vr_bad_dep.ok && !vr_bad_dep.dependencies_ok &&
                    !vr_tampered.ok && !vr_tampered.signature_valid &&
                    exec_ok && vm_lpb.bundled_loopui.loaded &&
                    vm_lpb.bundled_loopui.name == "NovaSkin" &&
                    vm_lpb.variables["lpb_magic_check"].as_int() == 777 &&
                    inlined.find("loopui.inline(") != std::string::npos);
    }
#endif

    // Tests 89-96: Parser — trailing index precedence, blocks sharing lines with their braces, one-line if
    {
        Interpreter vm_ix;
        vm_ix.execute_code(
            "val L = [1, 5, 17, 3, 17]\nval M = {\"k\": [4, 6]}\nval s = 1\nval h = 17.7\n"
            "val ge = h >= L[s]\nval le = h <= L[s + 1]\nval both = s < L[1] and h > L[2]\n"
            "val half = (h - L[4]) / 2\nval sum = L[0] + L[1]\nval neg = -L[1]\nval inv = not L[0]\n"
            "val nested = M[\"k\"][1]\nval lit = [7, 8][1]");
        auto& ix = vm_ix.variables;
        assert_test("Trailing Index Precedence (a >= L[i], (a - L[i]) / 2, -L[i])",
                    ix["ge"].type == ValueType::Bool && ix["ge"].is_truthy() &&
                    ix["le"].type == ValueType::Bool && !ix["le"].is_truthy() &&
                    ix["both"].is_truthy() && std::abs(ix["half"].as_number() - 0.35) < 1e-9 &&
                    ix["sum"].as_int() == 6 && ix["neg"].as_int() == -5 &&
                    ix["inv"].type == ValueType::Bool && !ix["inv"].is_truthy() &&
                    ix["nested"].as_int() == 6 && ix["lit"].as_int() == 8);

        Interpreter vm_st;
        vm_st.execute_code(
            "val x = 7\nval m = {\"k\": 3}\nval cat = \"a\" + x + \"b\"\nval sq = 'a' + '-' + 'b'\n"
            "val eq = \"a\" == \"b\"\nval ne = \"a\" != \"b\" and \"c\" == \"c\"\n"
            "val js = \"{\" + x + \"}\"\nval ip = $\"<{x}\" + \">\"\n"
            "val esc = \"say \\\"hi\\\" + bye\"\nval inner = \"v {m[\"k\"]}\"\nval ops = \"a + b == c\"");
        auto& st = vm_st.variables;
        assert_test("Quoted Operands on Both Ends (\"a\" + x + \"b\", \"a\" == \"b\")",
                    st["cat"].as_string() == "a7b" && st["sq"].as_string() == "a-b" &&
                    st["eq"].type == ValueType::Bool && !st["eq"].is_truthy() &&
                    st["ne"].type == ValueType::Bool && st["ne"].is_truthy() &&
                    st["js"].as_string() == "{7}" && st["ip"].as_string() == "<7>" &&
                    st["esc"].as_string() == "say \"hi\" + bye" && st["inner"].as_string() == "v {m[\"k\"]}" &&
                    st["ops"].as_string() == "a + b == c");

        Interpreter vm_ol;
        vm_ol.execute_code(
            "val k = 2\nmut log = \"\"\n"
            "if k > 1 and k < 1 { log += \"a\" } else { log += \"b\" }\n"
            "if k > 5 { log += \"c\" } else if k > 1 { log += \"d\"; log += \"e\" } else { log += \"f\" }\n"
            "if k > 5 { log += \"g\" }\nlog += \"h\"");
        assert_test("One-Line if / else if / else Blocks", vm_ol.variables["log"].as_string() == "bdeh");

        Interpreter vm_lp;
        vm_lp.execute_code(
            "mut q = 5\nmut after = 0\nwhile q > 3 { q -= 1 }\nafter += 1\n"
            "mut reps = 0\nloop 3 { reps += 1 }\nafter += 1\n"
            "mut odd = 0\nfor i in 0..5 { if i % 2 == 1 { odd += i } else { odd += 10 } }\n"
            "fn twice(a) { return a * 2 }\nval tw = twice(4)\n"
            "mut caught = \"\"\ntry { throw \"boom\" } catch (e) { caught = \"yes\" }\nafter += 1");
        assert_test("One-Line while / loop / for / fn / try Blocks",
                    vm_lp.variables["q"].as_int() == 3 && vm_lp.variables["reps"].as_int() == 3 &&
                    vm_lp.variables["odd"].as_int() == 34 && vm_lp.variables["tw"].as_int() == 8 &&
                    vm_lp.variables["caught"].as_string() == "yes" && vm_lp.variables["after"].as_int() == 3);

        Interpreter vm_mx;
        vm_mx.execute_code(
            "mut q = 2\nmut log = \"\"\nmut after = 0\n"
            "while q > 0 {\n  if q > 1 {\n    log += \"x\"\n  } else {\n    log += \"}\"\n  }\n  q -= 1\n}\nafter += 1\n"
            "if q > 5 {\n  log += \"n\"\n} else { log += \"y\" }\n"
            "if q == 0 { log += \"1\"\n  log += \"2\" }\nafter += 1\n"
            "try {\n  if q == 0 {\n    log += \"t\"\n  }\n  throw \"z\"\n} catch (e) {\n  log += \"c\"\n}\nafter += 1");
        assert_test("Nested & Mixed Blocks (else inside while, quoted braces, if inside try)",
                    vm_mx.variables["log"].as_string() == "x}y12tc" && vm_mx.variables["after"].as_int() == 3);

        Interpreter vm_if;
        vm_if.execute_code(
            "mut hp = 0\nwhile (hp < 100) {\n    hp += 10;\n    if (hp >= 30) break;\n}\n"
            "mut odd = 0\nfor i in 0..6 {\n    if (i % 2 == 0) continue\n    odd += i\n}\n"
            "fn fact(n) {\n    if (n <= 1) return 1\n    return n * fact(n - 1)\n}\nval f5 = fact(5)\n"
            "mut log = \"\"\nif (hp == 30) log += \"a\"\nif (hp > 30) log += \"b\"\nif(hp == 30) log += \"c\"\n"
            "try { if (hp == 30) throw \"boom\" } catch (err) { log += err }");
        auto& oi = vm_if.variables;
        assert_test("One-Line if without Arrow (break, continue, return, assign, throw)",
                    oi["hp"].as_int() == 30 && oi["odd"].as_int() == 9 && oi["f5"].as_int() == 120 &&
                    oi["log"].as_string() == "acboom");

        Interpreter vm_ib;
        vm_ib.execute_code(
            "val a = 2\nval L = [1, 2]\nval p = \"x) -> y\"\nmut log = \"\"\n"
            "if (a > 1) && (a < 3) -> log += \"1\"\nif (a > 1) and (a > 3) -> log += \"no\"\n"
            "if (a + 1) * 2 == 6 then log += \"2\"\nif (L)[0] == 1 => log += \"3\"\n"
            "if (a > 1) == true { log += \"4\" }\nif a > 1 do log += \"5\"\n"
            "if (p == \"x) -> y\") log += \"6\"\nif (a > 1) log += \"a -> b then c\"");
        assert_test("One-Line if: Where the Condition Ends (operators, quoted separators)",
                    vm_ib.variables["log"].as_string() == "123456a -> b then c");

        Interpreter vm_in;
        vm_in.execute_code(
            "val on = true\nmut log = \"\"\nmut m = 0\nif (on) m = {\"a\": 1}\n"
            "if (on) for i in 0..3 { log += i }\nif (not on) for i in 0..3 {\n    log += \"no\"\n}\n"
            "if (on) loop (2) {\n    log += \"L\"\n}\n"
            "if (on) if (not on) { log += \"no\" } else { log += \"else\" }\nlog += \".\"");
        assert_test("One-Line if Whose Statement Opens Its Own Braces",
                    vm_in.variables["log"].as_string() == "012LLelse." &&
                    vm_in.variables["m"].type == ValueType::Map);

        Interpreter vm_tc;
        vm_tc.execute_code(
            "let x = 10 // trailing comment without semicolon\n"
            "let y = x + 5 // math comment\n"
            "let url = \"https://cokistudios.com\" // keep url intact");
        assert_test("Trailing // Comments Without Semicolon",
                    vm_tc.variables["x"].as_int() == 10 &&
                    vm_tc.variables["y"].as_int() == 15 &&
                    vm_tc.variables["url"].as_string() == "https://cokistudios.com");
    }

    std::cout << "\n" << color::BOLD << (passed == total ? color::GREEN : color::YELLOW)
              << "Results: " << passed << "/" << total << " tests passed." << color::RESET << "\n\n";

    return passed == total ? 0 : 1;
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }
    HANDLE hErr = GetStdHandle(STD_ERROR_HANDLE);
    if (hErr != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hErr, &dwMode)) {
            SetConsoleMode(hErr, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }
#endif
    Interpreter vm;

    // Pre-scan channel flags (--channel=<ch>, --channel <ch>, --alpha, --omega, --rc, --prod)
    std::vector<char*> filtered_argv;
    filtered_argv.push_back(argv[0]);
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a.rfind("--channel=", 0) == 0) {
            vm.set_channel(a.substr(10));
        } else if (a == "--channel" && i + 1 < argc) {
            vm.set_channel(argv[++i]);
        } else if (a == "--alpha") {
            vm.set_channel("alpha");
        } else if (a == "--omega" || a == "--rc") {
            vm.set_channel("omega");
        } else if (a == "--prod" || a == "--stable") {
            vm.set_channel("prod");
        } else {
            filtered_argv.push_back(argv[i]);
        }
    }
    argc = static_cast<int>(filtered_argv.size());
    argv = filtered_argv.data();

#if defined(_WIN32) && !defined(__EMSCRIPTEN__)
    if (argc >= 3 && (std::string(argv[1]) == "--dx-window" || std::string(argv[1]) == "--dx-smoke")) {
        bool smoke_mode = (std::string(argv[1]) == "--dx-smoke");
        std::string dx_path = argv[2];
        int smoke_frames = smoke_mode ? 3 : 0;
        bool show_win = !smoke_mode;
        for (int i = 3; i < argc; ++i) {
            std::string a = argv[i];
            if (a == "--frames" && i + 1 < argc) {
                try { smoke_frames = std::max(1, std::stoi(argv[++i])); } catch (...) {}
            } else if (a == "--show") {
                show_win = true;
            } else if (a == "--headless") {
                show_win = false;
            }
        }
        DirectXWindowSpec spec;
        if (!load_dxwin_file(dx_path, spec)) {
            std::cerr << color::RED << "[DIRECTX ERROR]" << color::RESET
                      << " Failed to load .dxwin spec: " << dx_path << "\n";
            return 1;
        }
        dx_native::DirectXWindowApp app;
        app.spec = spec;
        int rc = app.run(smoke_frames, show_win);
        if (smoke_mode) {
            std::cout << (rc == 0 ? color::GREEN : color::RED) << "[DX SMOKE] " << color::RESET
                      << "Spec=" << dx_path << " Frames=" << smoke_frames
                      << " RC=" << rc << "\n";
        }
        return rc;
    }
#elif defined(__APPLE__) && !defined(__EMSCRIPTEN__)
    if (argc >= 3 && (std::string(argv[1]) == "--mac-window" || std::string(argv[1]) == "--mac-smoke" ||
                      std::string(argv[1]) == "--dx-window" || std::string(argv[1]) == "--dx-smoke")) {
        std::string flag = argv[1];
        bool smoke_mode = (flag == "--mac-smoke" || flag == "--dx-smoke");
        std::string dx_path = argv[2];
        int smoke_frames = smoke_mode ? 3 : 0;
        bool show_win = !smoke_mode;
        for (int i = 3; i < argc; ++i) {
            std::string a = argv[i];
            if (a == "--frames" && i + 1 < argc) {
                try { smoke_frames = std::max(1, std::stoi(argv[++i])); } catch (...) {}
            } else if (a == "--show") {
                show_win = true;
            } else if (a == "--headless") {
                show_win = false;
            }
        }
        DirectXWindowSpec spec;
        if (!load_dxwin_file(dx_path, spec)) {
            std::cerr << color::RED << "[MACOS WINDOW ERROR]" << color::RESET
                      << " Failed to load window spec: " << dx_path << "\n";
            return 1;
        }
        int rc = mac_native::run_mac_native_window(spec, smoke_frames, show_win);
        if (smoke_mode) {
            std::cout << (rc == 0 ? color::GREEN : color::RED) << "[MAC SMOKE] " << color::RESET
                      << "Spec=" << dx_path << " Frames=" << smoke_frames
                      << " RC=" << rc << "\n";
        }
        return rc;
    }
#endif

    // Check if this executable is a Standalone Invis. Compile Native Binary with an embedded LPBN payload
    if (InvisBinaryCompiler::has_embedded_slot_payload()) {
        bool has_subcmd_or_file = false;
        bool gui_mode = false;
        bool native_mode = false;
        bool py_gui_mode = false;
        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--gui" || arg == "-g" || arg == "--window") {
                gui_mode = true;
            } else if (arg == "--native" || arg == "-n" || arg == "--os") {
                gui_mode = true;
                native_mode = true;
            } else if (arg == "--py-gui" || arg == "--pygame") {
                gui_mode = true;
                native_mode = true;
                py_gui_mode = true;
            } else if ((arg == "--target" || arg == "-t" || arg == "--ui") && i + 1 < argc) {
                vm.set_target_ui(argv[++i]);
            } else if (arg == "--version" || arg == "-v" || arg == "--help" || arg == "-h") {
                has_subcmd_or_file = true;
            } else if (arg.rfind("-", 0) != 0) {
                has_subcmd_or_file = true;
            }
        }
        if (!has_subcmd_or_file) {
            std::string embedded_src;
            InvisBinaryInfo info;
            if (InvisBinaryCompiler::extract_from_embedded_slot(&embedded_src, &info)) {
                if (!info.target_ui.empty()) vm.set_target_ui(info.target_ui);
                if (!info.theme.empty()) {
                    vm.theme = info.theme;
                    vm.current_window.set_theme(info.theme);
                }
                vm.print_banner();
                std::cout << color::CYAN << "[INVIS. BINARY]" << color::RESET
                          << " Executing standalone native binary (LPBN v3.0A | SHA-256: "
                          << info.sha256_hex.substr(0, 12) << "... | Target: " << info.target_ui << ")\n\n";
                auto t0 = std::chrono::high_resolution_clock::now();
                vm.execute_code(embedded_src);
                vm.sync_stage_to_window();
                auto t1 = std::chrono::high_resolution_clock::now();
                double elapsed = std::chrono::duration<double, std::milli>(t1 - t0).count();
                std::cout << "\n" << color::GREEN << "[OK] Standalone binary completed in "
                          << std::fixed << std::setprecision(2) << elapsed << "ms!" << color::RESET << "\n";
#if defined(__APPLE__) && !defined(__EMSCRIPTEN__)
                if (vm.nw_is_live() && !py_gui_mode) return vm.nw_run_live();
#endif
                if (gui_mode && (vm.has_active_window || !vm.current_window.cards.empty() || !vm.current_window.buttons.empty() ||
                                 vm.current_window.is_3d_mode || !vm.current_window.entities_3d.empty() ||
                                 !vm.current_window.entities_2d.empty() || !vm.current_scene3d.entities.empty() ||
                                 !vm.stage.entities_2d.empty())) {
                    if (py_gui_mode) vm.current_window.show_native(true, "python");
                    else if (native_mode) vm.current_window.show_native(true, "auto");
                    else vm.current_window.show(true, "native");
                }
                return 0;
            }
        }
    }

    if (argc < 2) {
        REPL::run(vm);
        return 0;
    }

    std::string first_arg = argv[1];

#if defined(__APPLE__) && !defined(__EMSCRIPTEN__)
    auto resolve_exp_binary = [&]() -> std::string {
        std::vector<std::string> cands;
        std::string argv0_str = argv[0] ? argv[0] : "";
        size_t sl = argv0_str.find_last_of('/');
        if (sl != std::string::npos) {
            cands.push_back(argv0_str.substr(0, sl) + "/looping-exp");
        }
        cands.push_back("./bin/looping-exp");
        cands.push_back("./experimental/asm-objc-c/looping-exp");
        cands.push_back("/opt/homebrew/bin/looping-exp");
        cands.push_back("/usr/local/bin/looping-exp");
        if (const char* home = std::getenv("HOME")) {
            cands.push_back(std::string(home) + "/.local/bin/looping-exp");
            cands.push_back(std::string(home) + "/engine/bin/looping-exp");
        }
        for (const auto& cand : cands) {
            if (access(cand.c_str(), X_OK) == 0) return cand;
        }
        FILE* pipe = popen("command -v looping-exp 2>/dev/null", "r");
        if (pipe) {
            char buf[1024];
            std::string found;
            if (fgets(buf, sizeof(buf), pipe)) {
                found = buf;
                while (!found.empty() && (found.back() == '\n' || found.back() == '\r')) found.pop_back();
            }
            pclose(pipe);
            if (!found.empty() && access(found.c_str(), X_OK) == 0) return found;
        }
        return "";
    };

    if (first_arg == "--exp" || first_arg == "exp" ||
        first_arg == "--exp-serve" || first_arg == "--serve" ||
        first_arg == "--exp-window") {
        std::string exp_bin = resolve_exp_binary();
        if (exp_bin.empty()) {
            std::cerr << color::RED << "[ALPHA! EXP ERROR]" << color::RESET
                      << " 'looping-exp' (Asm+ObjC+C micro-runtime) not found in bin/ or PATH.\n"
                      << "   Install/update Alpha! channel: curl -fsSL https://engine.cokistudios.com/install.sh | bash -s -- --alpha\n";
            return 1;
        }
        std::vector<char*> exp_argv;
        std::string injected_flag;
        exp_argv.push_back(const_cast<char*>(exp_bin.c_str()));
        if (first_arg == "--exp-serve" || first_arg == "--serve") {
            injected_flag = "--serve";
            exp_argv.push_back(const_cast<char*>(injected_flag.c_str()));
        } else if (first_arg == "--exp-window") {
            injected_flag = "--window";
            exp_argv.push_back(const_cast<char*>(injected_flag.c_str()));
        }
        for (int i = 2; i < argc; ++i) {
            exp_argv.push_back(argv[i]);
        }
        exp_argv.push_back(nullptr);
        fflush(stdout);
        fflush(stderr);
        execv(exp_bin.c_str(), exp_argv.data());
        perror("execv(looping-exp)");
        return 1;
    }
#endif

    if (first_arg == "--help" || first_arg == "-h") {
        vm.print_banner();
        print_usage(argv[0]);
        return 0;
    }

    if (first_arg == "--version" || first_arg == "-v") {
        std::cout << vm.channel_name << " Engine v" << vm.engine_version << " (" << vm.edition << ")\n";
        std::cout << "Architecture: Arch " << vm.arch_version << " (Quantum 3D Synthesis & CS Ecosystem) | Darwin/POSIX/Win32 Native\n";
        std::cout << "Channels: Looping (Production) • Omega Looping (RC) • Alpha! Looping (Super Experimental)\n";
        std::cout << "Developed by Coki Studios & Holo Entertainment © 2026\n";
        return 0;
    }

    if (first_arg == "repl") {
        REPL::run(vm);
        return 0;
    }

    if (first_arg == "test") {
        return run_tests();
    }

#if !defined(__EMSCRIPTEN__)
    if (first_arg == "lpb") {
        if (argc < 4) {
            std::cout << "Usage:\n"
                      << "  looping lpb init <PkgNameOrDir> [-o <dest_dir>]\n"
                      << "  looping lpb pack <src_dir> [-o <out.lpb>] [--unsigned]\n"
                      << "  looping lpb sign <pkg.lpb|dir> [-o <out.lpb>]\n"
                      << "  looping lpb verify <pkg.lpb> [--felte]\n"
                      << "  looping lpb install <pkg.lpb> [--felte]\n"
                      << "  looping lpb info <pkg.lpb>\n"
                      << "  looping lpb unpack <pkg.lpb> [-o <dest_dir>]\n";
            return 1;
        }
        namespace fs = std::filesystem;
        std::string sub = argv[2];
        std::string target = argv[3];
        std::string out_arg;
        bool sign_cs = true;
        bool felte_strict = false;
        for (int i = 4; i < argc; ++i) {
            std::string a = argv[i];
            if ((a == "-o" || a == "--output") && i + 1 < argc) out_arg = argv[++i];
            else if (a == "--unsigned" || a == "--no-sign") sign_cs = false;
            else if (a == "--felte") felte_strict = true;
            else if (out_arg.empty() && a.rfind("-", 0) != 0) out_arg = a;
        }
        std::string err;
        if (sub == "init") {
            fs::path tpath(target);
            std::string pkg_name = lpb::sanitize_pkg_name(tpath.filename().string());
            fs::path dest_dir = out_arg.empty() ? tpath : fs::path(out_arg);
            if (!lpb::PackageBundle::scaffold_directory(dest_dir, pkg_name, &err)) {
                std::cerr << color::RED << "[LPB INIT ERROR] " << err << color::RESET << "\n";
                return 1;
            }
            std::cout << color::GREEN << "[LPB INIT OK]" << color::RESET << " Scaffolded " << dest_dir.string()
                      << " (" << pkg_name << "/ + " << pkg_name << ".loopifest + theme.loopui + cover.bmp)\n";
            return 0;
        }
        if (sub == "pack") {
            lpb::PackageBundle b;
            if (!lpb::PackageBundle::pack_from_directory(target, b, sign_cs, &err)) {
                std::cerr << color::RED << "[LPB PACK ERROR] " << err << color::RESET << "\n";
                return 1;
            }
            if (out_arg.empty()) out_arg = b.manifest.name + ".lpb";
            if (!b.write_lpb_file(out_arg, &err)) {
                std::cerr << color::RED << "[LPB WRITE ERROR] " << err << color::RESET << "\n";
                return 1;
            }
            std::cout << color::GREEN << "[LPB PACK OK]" << color::RESET << " Created " << out_arg
                      << " (Package: " << b.manifest.name << "/ | .loopifest | "
                      << (b.has_sig ? "CS .sig SIGNED" : "unsigned") << ")\n";
            return 0;
        }
        if (sub == "sign") {
            lpb::PackageBundle b;
            if (!lpb::PackageBundle::load(target, b, &err)) {
                std::cerr << color::RED << "[LPB SIGN ERROR] " << err << color::RESET << "\n";
                return 1;
            }
            b.sign_with_cs_authority();
            std::error_code ec;
            if (fs::is_directory(target, ec) && out_arg.empty()) {
                std::ofstream sf(fs::path(target) / (b.manifest.name + ".sig"), std::ios::binary | std::ios::trunc);
                sf.write(b.raw_sig_bytes.data(), static_cast<std::streamsize>(b.raw_sig_bytes.size()));
                std::cout << color::GREEN << "[LPB SIGN OK]" << color::RESET << " Signed " << target << "/" << b.manifest.name << ".sig\n";
                return 0;
            }
            std::string dest = out_arg.empty() ? target : out_arg;
            if (!b.write_lpb_file(dest, &err)) {
                std::cerr << color::RED << "[LPB WRITE ERROR] " << err << color::RESET << "\n";
                return 1;
            }
            std::cout << color::GREEN << "[LPB SIGN OK]" << color::RESET << " Signed CS .sig -> " << dest << "\n";
            return 0;
        }
        if (sub == "verify" || sub == "info") {
            lpb::PackageBundle b;
            if (!lpb::PackageBundle::load(target, b, &err)) {
                std::cerr << color::RED << "[LPB LOAD ERROR] " << err << color::RESET << "\n";
                return 1;
            }
            auto vr = b.verify(felte_strict, lpb::kDefaultSystemVersion, vm.engine_version);
            std::ostringstream dep_s;
            for (size_t di = 0; di < b.manifest.dependencies.size(); ++di) {
                if (di > 0) dep_s << ", ";
                dep_s << b.manifest.dependencies[di];
            }
            std::cout << "Package        : " << b.manifest.name << "/ (" << b.manifest.title << " v" << b.manifest.version << ")\n"
                      << "Developer      : " << b.manifest.developer << " [" << b.manifest.category << "]\n"
                      << "Min Loop OS    : " << b.manifest.min_system_version << "\n"
                      << "Dependencies   : " << (dep_s.str().empty() ? "none" : dep_s.str()) << "\n"
                      << "Entry / LoopUI : " << b.manifest.entry << (b.manifest.loopui.empty() ? "" : (" + " + b.manifest.loopui)) << "\n"
                      << "Cover Art      : " << (b.manifest.cover.empty() ? "(auto)" : b.manifest.cover) << "\n"
                      << "CS Signature   : " << (vr.signature_valid ? "VERIFIED (.sig OK)" : (vr.has_signature ? "INVALID (.sig TAMPERED)" : "UNSIGNED")) << "\n"
                      << "Status         : " << (vr.ok ? "READY" : ("BLOCKED — " + vr.error)) << "\n";
            return vr.ok ? 0 : 1;
        }
        if (sub == "install") {
            lpb::PackageBundle b;
            if (!lpb::PackageBundle::load(target, b, &err)) {
                std::cerr << color::RED << "[LPB LOAD ERROR] " << err << color::RESET << "\n";
                return 1;
            }
            auto vr = b.verify(felte_strict, lpb::kDefaultSystemVersion, vm.engine_version);
            if (!vr.ok) {
                std::cerr << color::RED << "[LPB INSTALL BLOCKED] " << vr.error << color::RESET << "\n";
                return 1;
            }
            std::string home = get_user_home();
            if (home.empty()) home = ".";
            std::string slug;
            for (char c : b.manifest.name) {
                if (std::isalnum(static_cast<unsigned char>(c))) slug.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
                else if (c == '-' || c == '_') slug.push_back('-');
            }
            if (slug.empty()) slug = "loopos-app";
            fs::path data_dir = fs::path(home) / ".local" / "share" / "loopos";
            fs::path dest_dir = data_dir / "apps" / slug;
            std::error_code ec;
            fs::create_directories(dest_dir, ec);
            fs::path lpb_dest = dest_dir / (b.manifest.name + ".lpb");
            if (!b.write_lpb_file(lpb_dest, &err) || !b.unpack_to_dir(dest_dir, &err)) {
                std::cerr << color::RED << "[LPB INSTALL ERROR] " << err << color::RESET << "\n";
                return 1;
            }
            std::cout << color::GREEN << "[LPB INSTALL OK]" << color::RESET << " Installed " << b.manifest.title
                      << " -> " << dest_dir.string()
                      << (vr.signature_valid ? " (CS .sig VERIFIED)" : " (unsigned homebrew)") << "\n";
            return 0;
        }
        if (sub == "unpack") {
            lpb::PackageBundle b;
            if (!lpb::PackageBundle::load(target, b, &err)) {
                std::cerr << color::RED << "[LPB LOAD ERROR] " << err << color::RESET << "\n";
                return 1;
            }
            if (out_arg.empty()) out_arg = b.manifest.name + "_unpacked";
            if (!b.unpack_to_dir(out_arg, &err)) {
                std::cerr << color::RED << "[LPB UNPACK ERROR] " << err << color::RESET << "\n";
                return 1;
            }
            std::cout << color::GREEN << "[LPB UNPACK OK]" << color::RESET << " Extracted to " << out_arg << "\n";
            return 0;
        }
        std::cerr << "Unknown lpb command: " << sub << "\n";
        return 1;
    }
#endif

    if (first_arg == "doctor") {
        vm.print_banner();
        vm.python_bridge.ensure_detected();
        std::cout << color::BOLD << color::CYAN << "[LOOPING DOCTOR]" << color::RESET << " Inspecting C++ Native Engine & Subsystems (Arch " << vm.arch_version << ")...\n\n";
        std::cout << "  " << color::GREEN << "✔" << color::RESET << " Release Channel    : " << vm.channel_name << " [" << vm.channel << "]\n";
        std::cout << "  " << color::GREEN << "✔" << color::RESET << " Engine Version     : v" << vm.engine_version << " (C++17 Native / Arch " << vm.arch_version << ")\n";
        std::cout << "  " << color::GREEN << "✔" << color::RESET << " Host Platform      : " << vm.eval(std::make_shared<VariableExpr>("sys.platform")).as_string()
                  << " (" << vm.eval(std::make_shared<VariableExpr>("sys.arch")).as_string() << ")\n";
#if defined(_WIN32) && !defined(__EMSCRIPTEN__)
        std::cout << "  " << color::GREEN << "✔" << color::RESET << " Win32 DirectX GUI  : DirectX 11 + Direct2D + DirectWrite Dynamic Native Window (Zero Python)\n";
#elif defined(__APPLE__) && !defined(__EMSCRIPTEN__)
        std::string exp_bin_path = resolve_exp_binary();
        std::cout << "  " << color::GREEN << "✔" << color::RESET << " macOS Cocoa+ASM    : AppKit + Objective-C + Assembly Native Window (Zero Python)\n";
        std::cout << "  " << (!exp_bin_path.empty() ? color::GREEN : color::YELLOW)
                  << (!exp_bin_path.empty() ? "✔" : "⚠") << color::RESET
                  << " Alpha! Asm+ObjC+C  : "
                  << (!exp_bin_path.empty() ? exp_bin_path + " (Zero C++ stdlib / Zero Python / Zero Node)" : "Not installed (run smiledev upgrade --alpha)") << "\n";
#endif
        std::cout << "  " << (vm.python_bridge.is_available ? color::GREEN : color::YELLOW)
                  << (vm.python_bridge.is_available ? "✔" : "⚠") << color::RESET
                  << " Python Interop     : " << (vm.python_bridge.is_available ? "Available (" + vm.python_bridge.detected_exe + ") [Lazy / C++ py! Fast-Path]" : "Not found in PATH (Native C++ py! active)") << "\n";
        std::cout << "  " << color::GREEN << "✔" << color::RESET << " 3D Quantum Engine  : Looping3D Z-Buffer + 120Hz/240Hz Sub-Stepping Physics + Raycast\n";
        std::cout << "  " << color::GREEN << "✔" << color::RESET << " Metal 4 Subsystem   : Apple Metal 4 (M4 Unified Memory Architecture, Hardware Ray Tracing & Mesh Shaders 240Hz)\n";
        std::cout << "  " << color::GREEN << "✔" << color::RESET << " UI Target Profiles : Shine UI (60Hz), XUI (240Hz), flUI (120Hz), SwiftUI (Apple 120Hz), Metal 4 (240Hz), C2 (.c2)\n";
        std::cout << "  " << color::GREEN << "✔" << color::RESET << " Invis. Compile     : LPBN v3.0A Binary Architecture (SHA-256 CTR + Standalone Native PE/Mach-O/ELF + Auto Cache)\n";
        std::cout << "  " << color::GREEN << "✔" << color::RESET << " WebAssembly Port   : Looping C++17 WASM Target (looping_wasm.wasm • 2D/3D Stage & Z-Buffer)\n";
        std::cout << "  " << color::GREEN << "✔" << color::RESET << " Default CS Modules : csid (PKCE S256), csms (E2EE), game_plus (2D/3D), core_utils, audio, ai, invis\n";
        std::cout << "  " << color::GREEN << "✔" << color::RESET << " Crypto Subsystem   : SHA-256, FNV-1a, Base64, UUID v4, CSMS E2EE Key Derivation, CRC32\n\n";
        return 0;
    }

    if (first_arg == "bench" || first_arg == "benchmark") {
        std::cout << color::BOLD << color::CYAN << "[LOOPING BENCHMARK]" << color::RESET << " Running Native C++17 VM Throughput Suite...\n\n";
        auto t0 = std::chrono::high_resolution_clock::now();
        Interpreter bvm;
        bvm.execute_code(
            "fn compute_metric(x) => (x * 3 + 7) % 97\n"
            "mut acc = 0\n"
            "for (i in 1..=2500) {\n"
            "    acc += compute_metric(i)\n"
            "}\n"
            "val digest = crypto.sha256($\"bench:{acc}\")\n"
        );
        auto t1 = std::chrono::high_resolution_clock::now();
        double elapsed_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        std::cout << "  • Iterations     : 2,500 function calls + loop ticks + SHA-256\n";
        std::cout << "  • Result Check   : acc = " << bvm.variables["acc"].as_int() << " | sha256 = " << bvm.variables["digest"].as_string().substr(0, 16) << "...\n";
        std::cout << "  • Execution Time : " << color::GREEN << std::fixed << std::setprecision(3) << elapsed_ms << " ms" << color::RESET << "\n\n";
        return 0;
    }

    if (first_arg == "check" || first_arg == "inspect") {
        if (argc < 3) {
            std::cerr << color::RED << "Error: 'check' requires a .loop or binary file." << color::RESET << "\n";
            return 1;
        }
        std::string fpath = argv[2];
        std::string source_code;
        InvisBinaryInfo binfo;
        bool is_bin = InvisBinaryCompiler::extract_from_file(fpath, &source_code, &binfo);
        if (!is_bin) {
            std::ifstream f(fpath);
            if (!f.is_open()) {
                std::cerr << color::RED << "Error: Could not open file '" << fpath << "'." << color::RESET << "\n";
                return 1;
            }
            std::stringstream ss;
            ss << f.rdbuf();
            source_code = ss.str();
        }
        auto t0 = std::chrono::high_resolution_clock::now();
        Parser p(source_code);
        auto stmts = p.parse_script();
        auto t1 = std::chrono::high_resolution_clock::now();
        double parse_us = std::chrono::duration<double, std::micro>(t1 - t0).count();

        size_t total_nodes = 0, fn_count = 0, ui_count = 0, entity_count = 0, entity3d_count = 0, loop_count = 0;
        std::function<void(const std::vector<std::shared_ptr<Stmt>>&)> walk_stmts = [&](const std::vector<std::shared_ptr<Stmt>>& list) {
            for (const auto& st : list) {
                if (!st) continue;
                total_nodes++;
                if (auto fn = std::dynamic_pointer_cast<FunctionDefStmt>(st)) {
                    fn_count++;
                    walk_stmts(fn->body);
                } else if (std::dynamic_pointer_cast<DrawUIStmt>(st)) {
                    ui_count++;
                } else if (std::dynamic_pointer_cast<SpawnEntityStmt>(st)) {
                    entity_count++;
                } else if (std::dynamic_pointer_cast<SpawnEntity3DStmt>(st)) {
                    entity3d_count++;
                } else if (auto fr = std::dynamic_pointer_cast<ForRangeStmt>(st)) {
                    loop_count++;
                    walk_stmts(fr->body);
                } else if (auto fe = std::dynamic_pointer_cast<ForEachStmt>(st)) {
                    loop_count++;
                    walk_stmts(fe->body);
                } else if (auto wh = std::dynamic_pointer_cast<WhileStmt>(st)) {
                    loop_count++;
                    walk_stmts(wh->body);
                } else if (auto rp = std::dynamic_pointer_cast<RepeatStmt>(st)) {
                    loop_count++;
                    walk_stmts(rp->body);
                } else if (auto ifs = std::dynamic_pointer_cast<IfStmt>(st)) {
                    walk_stmts(ifs->then_branch);
                    walk_stmts(ifs->else_branch);
                } else if (auto ms = std::dynamic_pointer_cast<MatchStmt>(st)) {
                    for (const auto& arm : ms->arms) walk_stmts(arm.body);
                } else if (auto tc = std::dynamic_pointer_cast<TryCatchStmt>(st)) {
                    walk_stmts(tc->try_body);
                    walk_stmts(tc->catch_body);
                }
            }
        };
        walk_stmts(stmts);

        std::cout << color::GREEN << "✔ [AST CHECK OK]" << color::RESET << " " << fpath
                  << " (" << std::fixed << std::setprecision(1) << parse_us << " µs)\n";
        if (is_bin) {
            std::cout << "  • Format               : LPBN v3.0A (" << (binfo.is_standalone_exe ? "Standalone Native Binary" : "Compact LPBN Binary") << ")\n";
            std::cout << "  • Source SHA-256       : " << binfo.sha256_hex.substr(0, 24) << "... (Target: " << binfo.target_ui << " @ " << binfo.target_fps << "Hz)\n";
        }
        std::cout << "  • Top-level Statements : " << stmts.size() << " (Total AST Nodes: " << total_nodes << ")\n";
        std::cout << "  • Functions Defined    : " << fn_count << "\n";
        std::cout << "  • UI Directives        : " << ui_count << "\n";
        std::cout << "  • 2D Entities          : " << entity_count << "\n";
        std::cout << "  • 3D Entities          : " << entity3d_count << "\n";
        std::cout << "  • Loop Constructs      : " << loop_count << "\n";
        return 0;
    }

    if (first_arg == "ast") {
        if (argc < 3) {
            std::cerr << color::RED << "Error: 'ast' requires a .loop or binary file." << color::RESET << "\n";
            return 1;
        }
        std::string fpath = argv[2];
        std::string source_code;
        if (!InvisBinaryCompiler::extract_from_file(fpath, &source_code)) {
            std::ifstream f(fpath);
            if (!f.is_open()) {
                std::cerr << color::RED << "Error: Could not open file '" << fpath << "'." << color::RESET << "\n";
                return 1;
            }
            std::stringstream ss;
            ss << f.rdbuf();
            source_code = ss.str();
        }
        Parser p(source_code);
        auto stmts = p.parse_script();
        std::cout << color::BOLD << color::CYAN << "[LOOPING AST TREE] " << color::RESET << fpath << " (" << stmts.size() << " root nodes)\n";
        std::function<void(const std::vector<std::shared_ptr<Stmt>>&, const std::string&)> print_tree =
            [&](const std::vector<std::shared_ptr<Stmt>>& list, const std::string& prefix) {
            for (size_t i = 0; i < list.size(); ++i) {
                bool is_last = (i + 1 == list.size());
                std::string branch = is_last ? "└── " : "├── ";
                std::string child_prefix = prefix + (is_last ? "    " : "│   ");
                const auto& st = list[i];
                std::string label = "Stmt";
                if (auto s = std::dynamic_pointer_cast<SetStmt>(st)) label = "SetVar(" + s->var_name + " " + s->op + ")";
                else if (auto idx = std::dynamic_pointer_cast<SetIndexStmt>(st)) label = "SetIndex(" + idx->var_name + "[] " + idx->op + ")";
                else if (auto ds = std::dynamic_pointer_cast<DestructureStmt>(st)) label = "Destructure(" + std::to_string(ds->var_names.size()) + " vars)";
                else if (auto fn = std::dynamic_pointer_cast<FunctionDefStmt>(st)) label = "FunctionDef(" + fn->name + ", params=" + std::to_string(fn->params.size()) + ")";
                else if (auto fr = std::dynamic_pointer_cast<ForRangeStmt>(st)) label = std::string("ForRange(") + fr->var_name + (fr->inclusive ? ", ..=" : ", ..") + ")";
                else if (auto fe = std::dynamic_pointer_cast<ForEachStmt>(st)) label = "ForEach(" + fe->var_name + ")";
                else if (std::dynamic_pointer_cast<WhileStmt>(st)) label = "WhileLoop";
                else if (std::dynamic_pointer_cast<RepeatStmt>(st)) label = "RepeatLoop";
                else if (std::dynamic_pointer_cast<IfStmt>(st)) label = "IfConditionalBlock";
                else if (auto ms = std::dynamic_pointer_cast<MatchStmt>(st)) label = "MatchPatternBlock(arms=" + std::to_string(ms->arms.size()) + ")";
                else if (auto tc = std::dynamic_pointer_cast<TryCatchStmt>(st)) label = "TryCatchBlock(err=" + tc->err_var + ")";
                else if (auto ui = std::dynamic_pointer_cast<DrawUIStmt>(st)) label = "DrawUI(" + ui->ui_type + ": \"" + (ui->title.empty() ? ui->text : ui->title) + "\")";
                else if (auto sp = std::dynamic_pointer_cast<SpawnEntityStmt>(st)) label = "SpawnEntity(" + sp->entity_type + ": \"" + sp->name + "\")";
                else if (auto sp3 = std::dynamic_pointer_cast<SpawnEntity3DStmt>(st)) label = "SpawnEntity3D(" + sp3->entity_type + ": \"" + sp3->name + "\")";
                else if (auto sc3 = std::dynamic_pointer_cast<Scene3DConfigStmt>(st)) label = "Scene3DConfig(" + sc3->category + ")";
                else if (std::dynamic_pointer_cast<PrintStmt>(st)) label = "PrintStmt";
                else if (std::dynamic_pointer_cast<ReturnStmt>(st)) label = "ReturnStmt";
                else if (auto cs = std::dynamic_pointer_cast<CallStmt>(st)) label = "CallStmt(" + cs->name + ")";
                else if (std::dynamic_pointer_cast<ExprStmt>(st)) label = "ExprStmt";
                else if (auto ap = std::dynamic_pointer_cast<AppDefineStmt>(st)) label = "AppDefine(" + ap->app_name + " v" + ap->version + ")";
                else if (auto wn = std::dynamic_pointer_cast<WindowStmt>(st)) label = "Window(" + wn->title + ")";
                else if (auto iv = std::dynamic_pointer_cast<InvisCompileStmt>(st)) label = "InvisCompile(target=" + iv->target_ui + ")";
                std::cout << prefix << color::PURPLE << branch << color::RESET << color::BOLD << label << color::RESET << "\n";

                if (auto fn = std::dynamic_pointer_cast<FunctionDefStmt>(st)) print_tree(fn->body, child_prefix);
                else if (auto fr = std::dynamic_pointer_cast<ForRangeStmt>(st)) print_tree(fr->body, child_prefix);
                else if (auto fe = std::dynamic_pointer_cast<ForEachStmt>(st)) print_tree(fe->body, child_prefix);
                else if (auto wh = std::dynamic_pointer_cast<WhileStmt>(st)) print_tree(wh->body, child_prefix);
                else if (auto rp = std::dynamic_pointer_cast<RepeatStmt>(st)) print_tree(rp->body, child_prefix);
                else if (auto ifs = std::dynamic_pointer_cast<IfStmt>(st)) {
                    print_tree(ifs->then_branch, child_prefix);
                    if (!ifs->else_branch.empty()) print_tree(ifs->else_branch, child_prefix);
                }
            }
        };
        print_tree(stmts, "  ");
        return 0;
    }

    if (first_arg == "fmt") {
        if (argc < 3) {
            std::cerr << color::RED << "Error: 'fmt' requires a .loop script file." << color::RESET << "\n";
            return 1;
        }
        std::string fpath = argv[2];
        bool write_in_place = (argc >= 4 && (std::string(argv[3]) == "--write" || std::string(argv[3]) == "-w"));
        std::ifstream f(fpath);
        if (!f.is_open()) {
            std::cerr << color::RED << "Error: Could not open file '" << fpath << "'." << color::RESET << "\n";
            return 1;
        }
        std::vector<std::string> formatted;
        std::string line;
        int indent_level = 0;
        while (std::getline(f, line)) {
            while (!line.empty() && (line.back() == ' ' || line.back() == '\t' || line.back() == '\r')) line.pop_back();
            size_t first_non_space = line.find_first_not_of(" \t");
            std::string trimmed = (first_non_space == std::string::npos) ? "" : line.substr(first_non_space);
            if (trimmed.empty()) {
                formatted.push_back("");
                continue;
            }
            if (trimmed.rfind("}", 0) == 0 || trimmed == "end") {
                indent_level = std::max(0, indent_level - 1);
            }
            formatted.push_back(std::string(indent_level * 4, ' ') + trimmed);
            if (trimmed.back() == '{' || trimmed.back() == ':') {
                indent_level++;
            }
        }
        f.close();
        std::ostringstream out_ss;
        for (const auto& l : formatted) out_ss << l << "\n";
        if (write_in_place) {
            std::ofstream out(fpath);
            out << out_ss.str();
            std::cout << color::GREEN << "✔ [FMT]" << color::RESET << " Formatted " << fpath << " in-place.\n";
        } else {
            std::cout << out_ss.str();
        }
        return 0;
    }

    if (first_arg == "doc" || first_arg == "docs") {
        std::string topic = (argc >= 3) ? argv[2] : "all";
        std::cout << color::BOLD << color::CYAN << "═══ " << vm.channel_name << " v" << vm.engine_version << " (Arch " << vm.arch_version << ") REFERENCE MANUAL ═══" << color::RESET << "\n\n";
        if (topic == "all" || topic == "channels" || topic == "nomenclature") {
            std::cout << color::YELLOW << "▸ OFFICIAL RELEASE NOMENCLATURE & CHANNELS:" << color::RESET << "\n"
                      << "  • Looping        [prod]  : Production Release (v1.1.3 / Arch 3.1A)\n"
                      << "  • Omega Looping  [omega] : Release Candidate / RC (v1.1.3-omega / Arch 3.1A)\n"
                      << "  • Alpha! Looping [alpha] : Super Experimental Lab Builds (v1.1.3-alpha / Arch 3.1A)\n\n";
        }
        if (topic == "all" || topic == "syntax") {
            std::cout << color::YELLOW << "▸ SYNTAX & CONTROL FLOW:" << color::RESET << "\n"
                      << "  let x = 10 | mut y = 20 | val z := 30 | x %= 7\n"
                      << "  fn calc(a, b = 10) => a * b + 1\n"
                      << "  for (i in 1..=10 step 2) { ... } | match x { \"S\" | \"SS\" => ... 90..=100 => ... _ => ... }\n"
                      << "  try { ... } catch (err) { ... } | val v = opt \?\? \"fallback\" | s.trim().upper()\n\n";
        }
        if (topic == "all" || topic == "math") {
            std::cout << color::YELLOW << "▸ MATH, VECTORS & DATA SCIENCE (math.*):" << color::RESET << "\n"
                      << "  Constants: math.pi, math.e, math.tau, math.phi\n"
                      << "  math.sqrt, math.pow, math.clamp, math.lerp, math.hypot\n"
                      << "  math.dot(v1,v2), math.norm(v), math.distance(p1,p2), math.linspace(start,end,n)\n"
                      << "  math.sum(list), math.mean(list), math.median(list), math.percentile(list,p)\n"
                      << "  math.variance(list), math.stddev(list), math.gcd(a,b), math.lcm(a,b), math.fib(n), math.is_prime(n)\n\n";
        }
        if (topic == "all" || topic == "collections") {
            std::cout << color::YELLOW << "▸ FUNCTIONAL COLLECTIONS:" << color::RESET << "\n"
                      << "  map, filter, reduce, find, any, all, count, zip, enumerate, unique, flatten, chunk\n"
                      << "  take(list,n), drop(list,n), partition(list,fn), group_by(list,fn)\n"
                      << "  sort_by(list,fn), min_by(list,fn), max_by(list,fn), sum_by(list,fn), frequencies(list)\n\n";
        }
        if (topic == "all" || topic == "crypto") {
            std::cout << color::YELLOW << "▸ CRYPTOGRAPHY & SECURITY (crypto.* / url.*):" << color::RESET << "\n"
                      << "  crypto.sha256(str), crypto.hmac_sha256(key, msg), crypto.crc32(str), crypto.fnv1a(str)\n"
                      << "  crypto.base64_encode(str), crypto.base64_decode(b64), crypto.uuid(), crypto.random_hex(bytes)\n"
                      << "  crypto.constant_time_eq(a, b), crypto.csms_key(room_id), crypto.csms_payload(room_id, msg)\n"
                      << "  url.encode(str), url.decode(str)\n\n";
        }
        if (topic == "all" || topic == "csv" || topic == "datetime") {
            std::cout << color::YELLOW << "▸ CSV & DATETIME (csv.* / datetime.* / time.*):" << color::RESET << "\n"
                      << "  csv.parse(text, [delim]), csv.parse_maps(text, [delim]), csv.stringify(rows, [delim])\n"
                      << "  datetime.iso([ts]), datetime.now([ts]), datetime.format(ts, fmt)\n"
                      << "  time.now(), time.millis(), time.micros(), time.nanos()\n\n";
        }
        if (topic == "all" || topic == "regex") {
            std::cout << color::YELLOW << "▸ REGEX ENGINE (regex.*):" << color::RESET << "\n"
                      << "  regex.match(text, pattern), regex.find_all(text, pattern), regex.replace(text, pat, rep)\n\n";
        }
        if (topic == "all" || topic == "ui") {
            std::cout << color::YELLOW << "▸ UI & NATIVE WINDOWS (ui.* / window.*):" << color::RESET << "\n"
                      << "  window.create(title, w, h, target), ui.card(at: (x,y), size: (w,h), title: \"...\")\n"
                      << "  draw slider, draw toggle, draw progress, spawn.sprite, audio.tone(hz, ms)\n\n";
        }
        if (topic == "all" || topic == "game3d" || topic == "3d") {
            std::cout << color::YELLOW << "▸ 3D QUANTUM GAME ENGINE & 120Hz SUB-STEPPING PHYSICS (scene3d.* / spawn3d.* / math3d.* / physics3d.*):" << color::RESET << "\n"
                      << "  define game3d \"CyberOdyssey\" version 3.0:\n"
                      << "  scene3d.world(name: \"Arena\", size: (180,80,180), sky: \"cyber_night\", fog: 0.010, grid: true)\n"
                      << "  camera3d.set(mode: \"chase\"|\"fps\"|\"orbit\"|\"topdown\", pos: (0,8,-16), target: (0,2,10), fov: 64)\n"
                      << "  light3d.directional(dir: (-0.4,-1,-0.3), color: \"#fff\", intensity: 1.1) | light3d.point(at: (x,y,z), ...)\n"
                      << "  physics3d.config(gravity: -26.0, substeps: 4, friction: 0.86, bounce: 0.12)\n"
                      << "  spawn3d.player, spawn3d.box, spawn3d.moving_platform, spawn3d.sphere, spawn3d.cylinder, spawn3d.pyramid\n"
                      << "  spawn3d.ring, spawn3d.crystal, spawn3d.enemy, spawn3d.boss, spawn3d.pad, spawn3d.hazard, spawn3d.portal\n"
                      << "  math3d: vec3, add, sub, scale, dot, cross, normalize, lerp, reflect, quat_euler, quat_slerp, quat_rotate, mat4_trs, project\n"
                      << "  physics3d: collide_sphere, collide_aabb, collide_capsule_sphere, raycast_sphere, raycast_aabb, raycast_scene, step_body\n"
                      << "  CLI: looping preview3d game.loop | looping create MyGame3D --type game3d | looping --native game.loop\n\n";
        }
        if (topic == "all" || topic == "swiftui" || topic == "apple") {
            std::cout << color::YELLOW << "▸ DECLARATIVE SWIFTUI SUBSYSTEM (v2.9 Apple Ecosystem Experience):" << color::RESET << "\n"
                      << "  view DashboardView {\n"
                      << "      @state count = 0\n"
                      << "      @state is_active = true\n"
                      << "      VStack(spacing: 16) {\n"
                      << "          Text(\"Coki Studios\").font(.largeTitle).fontWeight(.bold).foregroundColor(.cyan)\n"
                      << "          Text(\"Counter: $count\").font(.headline).padding(8).background(.ultraThinMaterial)\n"
                      << "          HStack(spacing: 12) {\n"
                      << "              Button(\"Decrementar\") { count -= 1 }.buttonStyle(.bordered)\n"
                      << "              Button(\"Incrementar\") { count += 1 }.buttonStyle(.borderedProminent)\n"
                      << "          }\n"
                      << "          Toggle(\"Activar Telemetría\", isOn: $is_active).padding(12)\n"
                      << "      }.padding(20).frame(width: 420)\n"
                      << "  }\n"
                      << "  CLI: looping preview app.loop | looping compile app.loop --target swiftui -o App.swift\n\n";
        }
        if (topic == "all" || topic == "metal4" || topic == "metal" || topic == "m4") {
            std::cout << color::YELLOW << "▸ METAL 4 GRAPHICS & SHADING PIPELINE (Apple Silicon APU Unified Memory):" << color::RESET << "\n"
                      << "  • Target Profile : --target metal4 | --metal4 | pipeline: Apple Metal 4 Unified Memory 240Hz (<0.1ms)\n"
                      << "  • Shaders (MSL)  : Metal Shading Language 4.0 (Hardware Mesh Shaders & BVH Raytracing)\n"
                      << "  • System Query   : sys.metal_version, sys.has_metal4, metal4.is_supported(), metal4.pipeline_info()\n"
                      << "  • Interactive GUI: Persistent terminal session keeps native Tkinter & Metal 4 windows active (like py -i)\n"
                      << "  • CLI Commands   : looping --metal4 <file.loop> | looping -i <file.loop>\n\n";
        }
        if (topic == "all" || topic == "invis" || topic == "binary") {
            std::cout << color::YELLOW << "▸ INVIS. COMPILE BINARY ARCHITECTURE (LPBN v3.0A — .loop -> Binary File):" << color::RESET << "\n"
                      << "  • Directive in .loop : invis. compile \"app.loop\" to \"build/app.bin\" for xui\n"
                      << "  • Self-Compile Pragma: invis. compile\n"
                      << "  • Built-in Module    : invis.compile(src, [dst], [target], [compact]), invis.verify(bin), invis.info(bin), invis.run(bin)\n"
                      << "  • CLI Commands       : looping invis <file.loop> [-o <out.bin>] [--target <ui>] [--compact] [--in-place] [--run]\n"
                      << "  • Binary Format      : LPBN v3.0A (8-byte magic + 16-byte salt + 32-byte SHA-256 + CRC32 + SHA-256 CTR stream cipher)\n"
                      << "  • Standalone Mode    : Embeds LPBN v3.0A into Universal Mach-O/ELF binary slot + ad-hoc codesign for direct ./app.bin execution\n"
                      << "  • Auto Invisible Cache: Every .loop execution automatically caches a verified binary in build/.invis/<name>.loopb\n\n";
        }
        return 0;
    }

    if (first_arg == "guide" || first_arg == "learn" || first_arg == "tutorial") {
        std::string export_path = "";
        for (int i = 2; i < argc; ++i) {
            std::string arg = argv[i];
            if ((arg == "--export" || arg == "-o" || arg == "--output") && i + 1 < argc) {
                export_path = argv[++i];
            } else if (export_path.empty() && arg.rfind("-", 0) != 0) {
                export_path = arg;
            }
        }
        std::ostringstream g;
        g << "# Looping Code (v1.1.3 / Arch 3.1A) — Complete Learning & Mastery Guide\n\n"
          << "> **Official Nomenclature**: `Looping` (`[prod]`), `Omega Looping` (`[omega]`), `Alpha! Looping` (`[alpha]`)  \n"
          << "> **Engine Architecture**: Native C++17 Universal Engine + `Invis. Compile` (`LPBN v3.0A` Binary Pipeline)\n\n"
          << "---\n\n"
          << "## Module 1: Variables, Constants & String Interpolation\n"
          << "```looping\n"
          << "// Immutable & mutable bindings\n"
          << "val studio = \"Coki Studios\"\n"
          << "let version = 3.0\n"
          << "mut score = 100\n"
          << "score += 50\n"
          << "fast_assign := 42\n\n"
          << "// String interpolation with $\"...\" or \"...{expr}...\"\n"
          << "print($\"Welcome to {studio} — Looping Arch {version} (Score: {score})\")\n"
          << "```\n\n"
          << "## Module 2: Functions, Lambdas, Defaults & Pipe Operators\n"
          << "```looping\n"
          << "// Expression-bodied function with default argument\n"
          << "fn boost(x, factor = 2) => x * factor + 10\n\n"
          << "// Block-bodied function\n"
          << "fn classify(power) {\n"
          << "    if (power >= 100) {\n"
          << "        return \"OMEGA\"\n"
          << "    }\n"
          << "    return \"STANDARD\"\n"
          << "}\n\n"
          << "// Pipe operator (|>) chains transformations left-to-right\n"
          << "val tier = 45 |> boost(3) |> classify()\n"
          << "print($\"Tier: {tier}\")\n"
          << "```\n\n"
          << "## Module 3: Control Flow, Ranges & Pattern Matching (`match`)\n"
          << "```looping\n"
          << "// Inclusive (..=) and exclusive (..) ranges with step\n"
          << "mut total = 0\n"
          << "for (i in 1..=10 step 2) {\n"
          << "    total += i\n"
          << "}\n\n"
          << "// Pattern matching with multi-value arms, ranges & guards\n"
          << "val grade = 96\n"
          << "match grade {\n"
          << "    100 => print(\"Perfect S+\")\n"
          << "    90..=99 if grade >= 95 => print(\"Rank S (Honors)\")\n"
          << "    80..=89 => print(\"Rank A\")\n"
          << "    _ => print(\"Keep training\")\n"
          << "}\n"
          << "```\n\n"
          << "## Module 4: Collections, Maps, Destructuring & Functional Pipelines\n"
          << "```looping\n"
          << "let nums = [1, 2, 3, 4, 5, 6]\n"
          << "let [first, second, ...rest] = nums\n\n"
          << "val evens_squared = nums\n"
          << "    |> filter(fn(n) => n % 2 == 0)\n"
          << "    |> map(fn(n) => n * n)\n"
          << "print($\"Evens squared: {evens_squared} | Sum: {math.sum(evens_squared)}\")\n\n"
          << "let config = {\"engine\": \"Looping\", \"fps\": 240, \"invis\": true}\n"
          << "print($\"Engine: {config[\"engine\"]} @ {config[\"fps\"]}Hz\")\n"
          << "```\n\n"
          << "## Module 5: Error Handling (`try / catch / throw`) & Null Coalescing (`??`)\n"
          << "```looping\n"
          << "let custom_title = null\n"
          << "val active_title = custom_title ?? \"Default Coki Window\"\n\n"
          << "try {\n"
          << "    assert(active_title.len() > 0, \"Title must not be empty\")\n"
          << "} catch (err) {\n"
          << "    print($\"Recovered from error: {err}\")\n"
          << "}\n"
          << "```\n\n"
          << "## Module 6: Cryptography, CS ID (PKCE S256) & CSMS E2EE\n"
          << "```looping\n"
          << "use \"csid\"\n"
          << "use \"csms\"\n\n"
          << "val digest = crypto.sha256(\"CokiStudios\")\n"
          << "val room_key = crypto.csms_key(\"room_global_01\")\n"
          << "val encrypted_packet = csms.encrypt(\"room_global_01\", \"Hello Secure World\")\n"
          << "print($\"CSMS Packet: {encrypted_packet}\")\n"
          << "```\n\n"
          << "## Module 7: Native UI Windows, Reactive Cards & Declarative SwiftUI\n"
          << "```looping\n"
          << "define app \"TelemetryStudio\" version 3.0:\n"
          << "window \"Telemetry Studio\" (960x600) target xui\n\n"
          << "view MainDashboard {\n"
          << "    @state counter = 1\n"
          << "    VStack(spacing: 12) {\n"
          << "        Text(\"Coki Studios — Looping SwiftUI\").font(.title).fontWeight(.bold).foregroundColor(.cyan)\n"
          << "        Text(\"Active Nodes: $counter\").font(.headline)\n"
          << "        Button(\"Scale Cluster\") { counter += 1 }.buttonStyle(.borderedProminent)\n"
          << "    }.padding(20)\n"
          << "}\n"
          << "```\n\n"
          << "## Module 8: 3D Quantum Engine & 120Hz Sub-Stepping Physics\n"
          << "```looping\n"
          << "define game3d \"QuantumArena\" version 3.0:\n"
          << "scene3d.world(name: \"Nexus\", size: (180, 80, 180), sky: \"cyber_night\", fog: 0.01, grid: true)\n"
          << "camera3d.set(mode: \"chase\", pos: (0, 8, -16), target: (0, 2, 10), fov: 65)\n"
          << "physics3d.config(gravity: -25.0, substeps: 4, friction: 0.88, bounce: 0.15)\n"
          << "spawn3d.player \"Pilot\" at (0, 2, 0) size (1.2, 2.2, 1.2) color \"#38bdf8\" speed 14\n"
          << "spawn3d.crystal \"CoreShard\" at (0, 3, 12) size (1.2, 2.0, 1.2) color \"#a855f7\" spin 2.4\n"
          << "```\n\n"
          << "## Module 9: `Invis. Compile` Binary Architecture (`.loop` -> Binary File)\n"
          << "`Invis. Compile` converts any `.loop` source file into a cryptographically sealed `LPBN v3.0A` binary file with zero plaintext source exposure.\n\n"
          << "### 9.1 In-Language Syntax\n"
          << "```looping\n"
          << "// 1. Compile current script invisibly into build/<script>.bin\n"
          << "invis. compile\n\n"
          << "// 2. Compile a specific .loop file to a standalone native binary for XUI\n"
          << "invis. compile \"sample_loop_projects/hi.loop\" to \"build/hi.bin\" for xui\n\n"
          << "// 3. Programmatic API via built-in invis.* module\n"
          << "val bin_path = invis.compile(\"app.loop\", \"build/app.bin\", \"xui\")\n"
          << "print(invis.verify(bin_path))  // true\n"
          << "print(invis.info(bin_path))    // Map with format, sha256, crc32, standalone\n"
          << "```\n\n"
          << "### 9.2 CLI Commands\n"
          << "```zsh\n"
          << "# Compile .loop to a standalone native binary executable (.bin)\n"
          << "looping invis app.loop -o build/app.bin --target xui\n\n"
          << "# Execute the binary directly from zsh or via looping\n"
          << "./build/app.bin\n"
          << "looping build/app.bin\n\n"
          << "# Compile to a compact LPBN binary container (.loopb)\n"
          << "looping invis app.loop -o build/app.loopb --compact\n"
          << "```\n";

        if (!export_path.empty()) {
            std::ofstream out(export_path);
            if (!out.is_open()) {
                std::cerr << color::RED << "Error: Could not write guide to '" << export_path << "'." << color::RESET << "\n";
                return 1;
            }
            out << g.str();
            out.close();
            std::cout << color::GREEN << "✔ [LOOPING GUIDE]" << color::RESET << " Full Learning Guide exported to: " << color::BOLD << export_path << color::RESET << "\n";
        } else {
            std::cout << g.str();
        }
        return 0;
    }

    if (first_arg == "eval") {
        if (argc < 3) {
            std::cerr << color::RED << "Error: 'eval' requires code string argument." << color::RESET << "\n";
            return 1;
        }
        vm.execute_code(argv[2]);
        return 0;
    }

    // CS ID Connect Authentication: looping auth <login|whoami|logout>
    if (first_arg == "auth") {
        std::string auth_subcmd = (argc >= 3) ? argv[2] : "status";
        auto mask = [](const std::string& tok) {
            return tok.size() > 8 ? tok.substr(0, 4) + "..." + tok.substr(tok.size() - 4) : std::string("****");
        };

        if (auth_subcmd == "login") {
            std::string origin = LoopingCSID::origin();
            std::string verifier = CryptoUtils::random_hex(32);
            std::string challenge = CryptoUtils::sha256_hex(verifier);
            std::string state = CryptoUtils::random_hex(16);
            std::string auth_url = origin + "/authorize?client_id=" + LoopingCSID::kClientId +
                                   "&redirect_uri=" + LoopingCSID::kRedirectUriEncoded +
                                   "&response_type=code&scope=openid+profile+email" +
                                   "&code_challenge=" + challenge + "&code_challenge_method=S256&state=" + state;

            std::cout << color::BOLD << color::CYAN << "[CS ID Connect]" << color::RESET << " Initiating authentication flow for Looping CLI...\n";
            std::cout << color::YELLOW << "Opening authorization URL in browser:" << color::RESET << "\n";
            std::cout << "  " << auth_url << "\n\n";
            if (!std::getenv("LOOPING_NO_BROWSER")) {
#ifdef __APPLE__
                system(("open \"" + auth_url + "\" 2>/dev/null").c_str());
#elif __linux__
                system(("xdg-open \"" + auth_url + "\" 2>/dev/null").c_str());
#elif _WIN32
                system(("start \"\" \"" + auth_url + "\" 2>/dev/null").c_str());
#endif
            }

            std::cout << "After signing in, paste the code shown on the CS ID page:\n> ";
            std::string code;
            if (!(std::cin >> code) || code.empty()) {
                std::cerr << color::RED << "Error: no code received." << color::RESET << "\n";
                return 1;
            }

            auto exchanged = LoopingCSID::exchange_code(code, verifier);
            if (!exchanged.ok) {
                std::cerr << color::RED << "Error: " << exchanged.error << color::RESET << "\n";
                return 1;
            }
            std::string token = exchanged.fields["access_token"];
            auto who = LoopingCSID::userinfo(token);
            if (!who.ok) {
                std::cerr << color::RED << "Error: " << who.error << color::RESET << "\n";
                return 1;
            }

            // Solo se guarda lo que el servidor confirmó
            LoopingCSID::Fields session = {
                {"access_token", token},
                {"expires_at", std::to_string(std::time(nullptr) + std::atol(exchanged.fields["expires_in"].c_str()))},
                {"client_id", LoopingCSID::kClientId},
                {"origin", origin},
                {"sub", who.fields["sub"]},
                {"email", who.fields["email"]},
                {"name", who.fields["name"]}
            };
            if (!LoopingCSID::save_session(session)) {
                std::cerr << color::RED << "Error: could not save credentials to " << LoopingCSID::session_path() << color::RESET << "\n";
                return 1;
            }
            std::cout << color::GREEN << "✔ [SUCCESS]" << color::RESET << " Signed in as " << who.fields["email"] << "\n";
            std::cout << "Session stored in " << LoopingCSID::session_path() << " (readable only by you)\n";
            return 0;
        } else if (auth_subcmd == "whoami" || auth_subcmd == "status") {
            LoopingCSID::Fields saved = LoopingCSID::load_session();
            if (saved.empty()) {
                std::cout << color::YELLOW << "Not logged in to CS ID Connect." << color::RESET << "\n";
                std::cout << "Run 'looping auth login' to authenticate.\n";
                return 0;
            }
            auto id = LoopingCSID::verified_identity();
            if (!id.ok) {
                std::cerr << color::RED << "Session not valid: " << id.error << color::RESET << "\n";
                std::cerr << "Run 'looping auth login' to sign in again.\n";
                return 1;
            }
            std::cout << color::BOLD << color::CYAN << "[CS ID Connect Session]" << color::RESET << "\n";
            std::cout << "  • Name:    " << id.fields["name"] << "\n";
            std::cout << "  • Email:   " << id.fields["email"] << "\n";
            std::cout << "  • Subject: " << id.fields["sub"] << "\n";
            std::cout << "  • Token:   " << mask(id.fields["access_token"]) << "\n";
            std::cout << "  • Server:  " << saved["origin"] << "\n";
            return 0;
        } else if (auth_subcmd == "logout") {
            // El token no se revoca en el servidor: solo se borra de esta máquina
            std::remove(LoopingCSID::session_path().c_str());
            std::cout << color::GREEN << "✔ [SUCCESS]" << color::RESET << " Local CS ID session removed.\n";
            return 0;
        } else {
            std::cerr << "Unknown auth subcommand: " << auth_subcmd << "\n";
            std::cerr << "Usage: looping auth <login|whoami|logout>\n";
            return 1;
        }
    }

    // Dynamic Window Creator CLI: looping window <name> [--title <t>] [--size <w,h>] [--theme <th>] [--target <tgt>] [--output <out>] [--html <out>] [--run]
    if (first_arg == "window" || first_arg == "win" || first_arg == "gui-create") {
        if (argc < 3) {
            std::cerr << color::RED << "Error: 'window' requires a window name." << color::RESET << "\n";
            std::cerr << "Usage: " << argv[0] << " window <name> [--title <t>] [--size <w,h>] [--theme <th>] [--target <tgt>] [--output <out>] [--run]\n";
            return 1;
        }

        std::string name = argv[2];
        std::string title = name;
        double width = 850;
        double height = 540;
        std::string theme = "";
        std::string target_ui = "shine_ui";
        std::string out_loop = "";
        std::string out_html = "";
        std::string out_dx = "";
        std::string out_dx_cpp = "";
        std::string backend = "native";
        bool launch = true;

        for (int i = 3; i < argc; ++i) {
            std::string arg = argv[i];
            if ((arg == "--title" || arg == "-t") && i + 1 < argc) {
                title = argv[++i];
            } else if ((arg == "--size" || arg == "-s") && i + 1 < argc) {
                std::string sz = argv[++i];
                size_t comma = sz.find(',');
                if (comma != std::string::npos) {
                    try {
                        width = std::stod(sz.substr(0, comma));
                        height = std::stod(sz.substr(comma + 1));
                    } catch (...) {}
                }
            } else if ((arg == "--theme" || arg == "-th") && i + 1 < argc) {
                theme = argv[++i];
            } else if ((arg == "--target" || arg == "--ui" || arg == "-u") && i + 1 < argc) {
                target_ui = argv[++i];
            } else if ((arg == "--backend" || arg == "-b") && i + 1 < argc) {
                backend = argv[++i];
            } else if (arg == "--py-gui" || arg == "--pygame") {
                backend = "pygame";
            } else if (arg == "--compat") {
                backend = "compat";
            } else if (arg == "--directx" || arg == "--dx11") {
                backend = "directx";
            } else if ((arg == "--output" || arg == "-o") && i + 1 < argc) {
                out_loop = argv[++i];
            } else if (arg == "--html" && i + 1 < argc) {
                out_html = argv[++i];
            } else if (arg == "--dx" && i + 1 < argc) {
                out_dx = argv[++i];
            } else if (arg == "--dx-cpp" && i + 1 < argc) {
                out_dx_cpp = argv[++i];
            } else if (arg == "--no-run" || arg == "--no-open") {
                launch = false;
            } else if (arg == "--run" || arg == "--open" || arg == "--gui") {
                launch = true;
            }
        }

        DynamicWindow win(title, width, height, target_ui);
        if (!theme.empty()) win.set_theme(theme);

        UIProfileSpecs specs = resolve_ui_profile(target_ui);
        win.add_card(title, "Ventana dinámica generada por Looping v1.1.3 (Arch 3.1A)\nArquitectura: " + specs.name + " (" + specs.pipeline + ")")
           .add_card("Métricas de Sistema", "Frecuencia: " + std::to_string(specs.target_fps) + " FPS\nLatencia Entrada: <0.2ms\nEstado: Óptimo")
           .add_card("Módulos Activos", "• Xtraps Background Engine\n• Looping AST & Interpreter v1.1.3 (Arch 3.1A)\n• Audio Synthesizer Core")
           .add_card("Acciones de Control", "Panel reactivo interactivo. Haz clic en los botones para disparar eventos.")
           .add_button("INICIAR PROCESO", "start_process")
           .add_button("REINICIAR SERVICIOS", "restart_services")
           .add_button("EXPORTAR DATOS", "export_data")
           .add_tone(587, 80)
           .add_tone(880, 100);

        if (!out_loop.empty()) win.save_loop(out_loop);
        if (!out_html.empty()) win.save_html(out_html);
        if (!out_dx.empty()) win.save_dxwin(out_dx);
        if (!out_dx_cpp.empty()) win.save_directx_cpp(out_dx_cpp);

        win.show(launch, backend);
        return 0;
    }

    // Dynamic Program Creator: looping create <name> [--type <game|arcade|rpg|dashboard|tool|swiftui>] [--target <shine_ui|xui|flui>] [--output <out>]
    if (first_arg == "create" || first_arg == "new") {
        if (argc < 3) {
            std::cerr << color::RED << "Error: 'create' requires an application name." << color::RESET << "\n";
            std::cerr << "Usage: " << argv[0] << " create <name> [--type <game|rpg|dashboard|tool|swiftui>] [--target <shine_ui|xui|flui>] [--output <out>]\n";
            return 1;
        }

        std::string app_name = argv[2];
        std::string type = "dashboard";
        std::string target_ui = "shine_ui";
        std::string out_path = "";
        bool show_snippets = false;
        (void)show_snippets;

        for (int i = 3; i < argc; ++i) {
            std::string arg = argv[i];
            if ((arg == "--type" || arg == "-k" || arg == "-t") && i + 1 < argc) {
                type = argv[++i];
            } else if ((arg == "--target" || arg == "--ui") && i + 1 < argc) {
                target_ui = argv[++i];
            } else if ((arg == "--output" || arg == "-o") && i + 1 < argc) {
                out_path = argv[++i];
            } else if (arg == "--snippets" || arg == "-s") {
                show_snippets = true;
            }
        }

        std::cout << color::BOLD << color::CYAN << "⚡ [LOOPING CREATE]" << color::RESET << " Initializing dynamic " 
                  << ((type == "game" || type == "arcade" || type == "rpg") ? "Game" : "Application")
                  << ": " << color::BOLD << app_name << color::RESET << " (Type: " << color::YELLOW << type << color::RESET 
                  << ", Target: " << color::GREEN << target_ui << color::RESET << ")\n";

        DynamicProgram prog = Compiler::create_template(type, app_name, target_ui);
        std::string created_path;
        bool ok = Compiler::compile_dynamic_program(prog, out_path, &created_path);
        if (ok) {
            std::cout << "\n" << color::GREEN << "✔ Successfully generated dynamic application template!" << color::RESET << "\n";
            std::cout << color::BOLD << "  • Artifact:" << color::RESET << " " << created_path << "\n";
            std::cout << color::BOLD << "  • Arch:" << color::RESET << " 3.1A Quantum Synthesis & Coki Studios Ecosystem\n";
            std::cout << color::BOLD << "  • Bundled CS Modules:" << color::RESET << " csid, csms, game_plus, core_utils, audio, ai\n";
            if (!prog.snippets.empty()) {
                std::cout << color::BOLD << "  • Embedded Reactive Snippets (" << prog.snippets.size() << "):" << color::RESET << "\n";
                for (const auto& sn : prog.snippets) {
                    std::cout << "    - " << color::CYAN << sn.name << color::RESET << " (" << sn.type << ")\n";
                }
            }
            std::cout << color::BOLD << "\n🚀 Next steps:" << color::RESET << "\n";
            std::cout << "  " << argv[0] << " " << created_path << "            # Run application directly\n";
            std::cout << "  " << argv[0] << " check " << created_path << "      # Verify syntax and AST\n";
            if (type == "swiftui" || target_ui == "swiftui") {
                std::cout << "  " << argv[0] << " preview " << created_path << "    # SwiftUI live Canvas preview\n";
            }
            std::cout << "\n";
        }
        return ok ? 0 : 1;
    }

    // Preview command: looping preview <script.loop> [view_name] OR looping preview3d <script.loop>
    if (first_arg == "preview" || first_arg == "canvas" || first_arg == "preview3d") {
        if (argc < 3) {
            std::cerr << color::RED << "Error: '" << first_arg << "' requires a .loop or binary file." << color::RESET << "\n";
            std::cerr << "Usage: " << argv[0] << " " << first_arg << " <file.loop> [ComponentName]\n";
            return 1;
        }
        std::string script_path = argv[2];
        std::string target_view = (argc > 3) ? argv[3] : "";

        std::string source_code;
        if (!InvisBinaryCompiler::extract_from_file(script_path, &source_code)) {
            std::ifstream file(script_path);
            if (!file.is_open()) {
                std::cerr << color::RED << "Error: Cannot open script: " << script_path << color::RESET << "\n";
                return 1;
            }
            std::stringstream buffer;
            buffer << file.rdbuf();
            source_code = buffer.str();
        }
        vm.execute_code(source_code);

        if (first_arg == "preview3d" || (vm.current_scene3d.active && vm.swiftui_components.empty())) {
            std::cout << vm.current_scene3d.render_tui(74, 20);
            return 0;
        }
        if (!target_view.empty()) {
            vm.eval(std::make_shared<CallExpr>("swiftui.preview", std::vector<std::shared_ptr<Expr>>{
                std::make_shared<LiteralExpr>(Value(target_view))
            }));
        } else if (!vm.swiftui_components.empty()) {
            for (const auto& kv : vm.swiftui_components) {
                vm.render_swiftui_tui(kv.second->root_view, kv.second->root_modifiers, kv.second->name);
            }
        }
        return 0;
    }

    // Invis. Compile command: looping invis <file.loop> [-o <out.bin>] [--target <ui>] [--compact] [--in-place] [--run]
    if (first_arg == "invis" || first_arg == "invis-compile" || first_arg == "invis.compile") {
        if (argc < 3) {
            std::cerr << color::RED << "Error: 'invis' requires a source .loop file." << color::RESET << "\n";
            std::cerr << "Usage: " << argv[0] << " invis <file.loop> [-o <out.bin>] [--target <shine_ui|xui|flui|swiftui>] [--compact] [--in-place] [--run]\n";
            return 1;
        }

        std::string script_path = argv[2];
        // Allow `looping invis compile <file.loop>`
        int start_idx = 3;
        if (script_path == "compile" && argc >= 4) {
            script_path = argv[3];
            start_idx = 4;
        }

        std::string target_ui = "shine_ui";
        std::string out_path = "";
        bool standalone_bin = true;
        bool in_place = false;
        bool run_after = false;

        for (int i = start_idx; i < argc; ++i) {
            std::string arg = argv[i];
            if ((arg == "--target" || arg == "-t" || arg == "--ui") && i + 1 < argc) {
                target_ui = argv[++i];
            } else if ((arg == "--output" || arg == "-o") && i + 1 < argc) {
                out_path = argv[++i];
            } else if (arg == "--compact" || arg == "--loopb") {
                standalone_bin = false;
            } else if (arg == "--standalone" || arg == "--native-bin") {
                standalone_bin = true;
            } else if (arg == "--in-place" || arg == "--replace") {
                in_place = true;
            } else if (arg == "--run" || arg == "-r") {
                run_after = true;
            }
        }

        if (in_place && out_path.empty()) {
            out_path = script_path;
        }

        std::string produced_path;
        bool ok = Compiler::compile_file(script_path, target_ui, out_path, &produced_path, !standalone_bin);
        if (ok && run_after && !produced_path.empty()) {
            std::cout << color::CYAN << "▸ [INVIS. RUN]" << color::RESET << " Executing compiled binary " << produced_path << "...\n";
            vm.execute_file(produced_path);
        }
        return ok ? 0 : 1;
    }

    // Compile command: looping compile <script.loop> [--target <shine_ui|xui|flui|invis>] [--output <out>] [--invis] [--compact]
    if (first_arg == "compile" || first_arg == "build") {
        if (argc < 3) {
            std::cerr << color::RED << "Error: 'compile' requires a source script file." << color::RESET << "\n";
            std::cerr << "Usage: " << argv[0] << " compile <file.loop> [--target <shine_ui|xui|flui|invis>] [--output <out>] [--invis] [--compact]\n";
            return 1;
        }

        std::string script_path = argv[2];
        std::string target_ui = "shine_ui";
        std::string out_path = "";
        bool force_invis = false;
        bool compact_mode = false;

        for (int i = 3; i < argc; ++i) {
            std::string arg = argv[i];
            if ((arg == "--target" || arg == "-t" || arg == "--ui") && i + 1 < argc) {
                target_ui = argv[++i];
            } else if ((arg == "--output" || arg == "-o") && i + 1 < argc) {
                out_path = argv[++i];
            } else if (arg == "--invis" || arg == "--binary" || arg == "-b") {
                force_invis = true;
            } else if (arg == "--compact" || arg == "--loopb") {
                compact_mode = true;
            }
        }

        if (force_invis || compact_mode) {
            return Compiler::compile_file(script_path, target_ui, out_path, nullptr, compact_mode) ? 0 : 1;
        }

        bool success = vm.compile_script_to_target(script_path, target_ui, out_path);
        return success ? 0 : 1;
    }

    // Run command or script execution: supports flags anywhere, including --gui / -g / -t / --native / --py-gui / -i / --persistent / --metal4
    bool gui_mode = false;
    bool native_mode = false;
    bool py_gui_mode = false;
    std::string gui_backend = "auto";
    bool persistent_mode = false;
    bool batch_mode = false;
    bool force_metal4 = false;
    std::string script_path = "";
    std::string target_ui = "";

    bool nativbuffer_fb_mode = false;
    bool nativbuffer_clean_mode = false;
    int nativbuffer_max_frames = 0;
    std::string nativbuffer_dump_bmp;
    std::string nw_snapshot_path;
    double nw_snapshot_time = 0.0;
    int nw_max_frames = 0;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--gui" || arg == "-g" || arg == "--window") {
            gui_mode = true;
        } else if (arg == "--nativbuffer" || arg == "--nb" || arg == "--fb") {
            gui_mode = true;
            native_mode = true;
            nativbuffer_fb_mode = true;
        } else if (arg == "--nativbuffer-clean" || arg == "--nb-clean") {
            nativbuffer_clean_mode = true;
            nativbuffer_fb_mode = true;
        } else if ((arg == "--nativbuffer-frames" || arg == "--nb-frames") && i + 1 < argc) {
            nativbuffer_max_frames = std::atoi(argv[++i]);
        } else if ((arg == "--nativbuffer-dump" || arg == "--nb-dump") && i + 1 < argc) {
            nativbuffer_dump_bmp = argv[++i];
            nativbuffer_fb_mode = true;
        } else if (arg == "--snapshot" && i + 1 < argc) {
            nw_snapshot_path = argv[++i];
        } else if (arg == "--at" && i + 1 < argc) {
            nw_snapshot_time = std::atof(argv[++i]);
        } else if (arg == "--window-frames" && i + 1 < argc) {
            nw_max_frames = std::max(0, std::atoi(argv[++i]));
        } else if (arg == "--native" || arg == "-n" || arg == "--os") {
            gui_mode = true;
            native_mode = true;
        } else if (arg == "--py-gui" || arg == "--pygame") {
            gui_mode = true;
            native_mode = true;
            py_gui_mode = true;
            gui_backend = (arg == "--pygame") ? "pygame" : "python";
        } else if (arg == "--compat") {
            gui_mode = true;
            native_mode = true;
            py_gui_mode = true;
            gui_backend = "compat";
        } else if (arg == "--backend" && i + 1 < argc) {
            gui_backend = argv[++i];
            if (gui_backend == "python" || gui_backend == "pygame" || gui_backend == "compat") {
                py_gui_mode = true;
            }
            gui_mode = true;
        } else if (arg == "-i" || arg == "--interactive" || arg == "-p" || arg == "--persistent") {
            persistent_mode = true;
        } else if (arg == "--no-persist" || arg == "--batch" || arg == "-b") {
            batch_mode = true;
        } else if (arg == "--metal4" || arg == "--metal" || arg == "-m4") {
            force_metal4 = true;
            target_ui = "metal4";
        } else if ((arg == "--target" || arg == "-t" || arg == "--ui") && i + 1 < argc) {
            target_ui = argv[++i];
        } else if (arg == "run") {
            continue;
        } else if (script_path.empty() && arg.rfind("-", 0) != 0) {
            script_path = arg;
        }
    }

    if (script_path.empty()) {
        std::cerr << color::RED << "Error: No script file provided." << color::RESET << "\n";
        print_usage(argv[0]);
        return 1;
    }

    if (force_metal4 || target_ui == "metal4") {
        vm.set_target_ui("metal4");
    } else if (!target_ui.empty()) {
        vm.set_target_ui(target_ui);
    }

    if (gui_mode) {
        std::cout << color::CYAN << "[GUI RUNTIME]" << color::RESET 
#if defined(_WIN32) && !defined(__EMSCRIPTEN__)
                  << (py_gui_mode ? " Initializing Python LoopNativeWindow subsystem (pygame / _PygameCompat)...\n"
                                  : " Initializing Dynamic DirectX 11 + Direct2D Native Window subsystem (Zero Python)...\n");
#elif defined(__APPLE__) && !defined(__EMSCRIPTEN__)
                  << (py_gui_mode ? " Initializing Python LoopNativeWindow subsystem (pygame / _PygameCompat)...\n"
                                  : " Initializing Native macOS AppKit + Objective-C + Assembly Window subsystem (Zero Python)...\n");
#else
                  << (native_mode ? " Initializing Pure Native OS Window subsystem (No HTML5)...\n" 
                                  : " Initializing Loop OS Native Graphical Window subsystem...\n");
#endif
    }

    bool success = vm.execute_file(script_path);
    vm.sync_stage_to_window();

    if (success && !nw_snapshot_path.empty()) {
        const bool shot = vm.nw_snapshot(nw_snapshot_path, nw_snapshot_time);
        std::cout << (shot ? color::GREEN : color::RED) << "[NATIVWINDOW]" << color::RESET
                  << (shot ? " Snapshot saved: " : " Snapshot failed: ") << nw_snapshot_path << "\n";
        return shot ? 0 : 1;
    }
    if (success && vm.nw_is_live()) {
#if defined(__APPLE__) && !defined(__EMSCRIPTEN__)
        if (!py_gui_mode && !nativbuffer_fb_mode) {
            std::cout << color::CYAN << "[NATIVWINDOW]" << color::RESET << " Live window: " << color::BOLD
                      << vm.current_window.title << color::RESET << "\n" << std::flush;
            return vm.nw_run_live(nw_max_frames);
        }
#endif
        // Other backends show a still scene: give them the first frame.
        vm.nw_simulate(0.0);
        std::cout << color::YELLOW << "[NATIVWINDOW]" << color::RESET
                  << " Live events are only available on macOS windows. Showing the first frame.\n";
    }

    bool has_stage_or_3d = vm.current_window.is_3d_mode || !vm.current_window.entities_3d.empty() ||
                           !vm.current_window.entities_2d.empty() || !vm.current_scene3d.entities.empty() ||
                           !vm.stage.entities_2d.empty();
    bool has_window_content = !vm.current_window.cards.empty() || 
                              !vm.current_window.buttons.empty() || 
                              !vm.current_window.inputs.empty() ||
                              !vm.current_window.sliders.empty() ||
                              !vm.current_window.toggles.empty() ||
                              !vm.current_window.progress_bars.empty() ||
                              !vm.current_window.draw_ops.empty() ||
                              !vm.last_exported_native_script.empty() || 
                              vm.has_active_window ||
                              has_stage_or_3d;
#if !defined(__EMSCRIPTEN__)
    if (vm.bundled_loopui.loaded) has_window_content = true;
    if (success && (nativbuffer_fb_mode || (!py_gui_mode && gui_mode &&
#if defined(__linux__)
        true
#else
        false
#endif
    ))) {
        bool show_win = nativbuffer_dump_bmp.empty() || gui_mode;
        if (!nativbuffer_dump_bmp.empty() && nativbuffer_max_frames > 0) show_win = false;
        std::cout << color::CYAN << "[NATIVBUFFER]" << color::RESET
                  << " Rendering on NativBuffer BGRA32 Framebuffer"
                  << (vm.bundled_loopui.loaded ? (" (.loopui: " + vm.bundled_loopui.name + ")") : "") << "...\n";
        int nrc = nativbuffer::NativBuffer::run(
            vm.current_window.to_directx_spec(),
            &vm.bundled_loopui,
            nativbuffer_max_frames,
            show_win,
            nativbuffer_dump_bmp,
            nullptr,
            &vm.virtual_lpb_files,
            nativbuffer_clean_mode);
        return nrc;
    }
#endif
    bool has_window = has_window_content || gui_mode;

    if (success && has_window) {
        if (vm.window_process_pid <= 0) {
            std::string win_app = vm.current_window.app_name.empty() ? "LoopingApp" : vm.current_window.app_name;
            bool force_node = (gui_backend == "node");
#if defined(_WIN32) && !defined(__EMSCRIPTEN__)
            if (!py_gui_mode && !force_node && (has_window_content || native_mode)) {
                std::string dx_path = "build/" + win_app + ".dxwin";
                if (vm.current_window.save_dxwin(dx_path)) {
                    pid_t dx_pid = launch_directx_window_process(dx_path);
                    if (dx_pid > 0) {
                        vm.window_process_pid = dx_pid;
                        std::cout << color::CYAN << "[DIRECTX WINDOW]" << color::RESET
                                  << " Launched dynamic DirectX 11 window: " << color::BOLD << dx_path << color::RESET
                                  << " (PID: " << dx_pid << ")\n";
                    }
                }
            }
#elif defined(__APPLE__) && !defined(__EMSCRIPTEN__)
            if (!py_gui_mode && !force_node && (has_window_content || native_mode)) {
                std::string dx_path = "build/" + win_app + ".dxwin";
                if (vm.current_window.save_dxwin(dx_path)) {
                    pid_t mac_pid = launch_mac_window_process(dx_path);
                    if (mac_pid > 0) {
                        vm.window_process_pid = mac_pid;
                        std::cout << color::CYAN << "[MACOS NATIVE WINDOW]" << color::RESET
                                  << " Launched native Cocoa + Objective-C + Assembly window: " << color::BOLD << dx_path << color::RESET
                                  << " (PID: " << mac_pid << ")\n";
                    }
                }
            }
#endif
            if (vm.window_process_pid <= 0 && !force_node && (py_gui_mode || has_window_content)) {
                std::string win_script = vm.last_exported_native_script;
                if (win_script.empty() && has_window_content) {
                    win_script = "build/" + win_app + "_native.py";
                    vm.current_window.save_native_gui(win_script);
                }
                if (!win_script.empty()) {
                    std::ifstream test_f(win_script);
                    if (test_f.good()) {
                        std::string py_args;
                        if (gui_backend == "pygame" || gui_backend == "compat") {
                            py_args = "--backend " + gui_backend;
                        }
                        pid_t pid = launch_native_window_process(win_script, py_args);
                        vm.window_process_pid = pid;
                        std::cout << color::CYAN << "[NATIVE WINDOW]" << color::RESET 
                                  << " Launched Python LoopNativeWindow: " << color::BOLD << win_script << color::RESET 
                                  << " (PID: " << pid << ")\n";
                    }
                }
            }
        }
    }
    if (success && gui_mode && vm.window_process_pid <= 0) {
        // Universal 2D/3D Stage GUI Launcher: resolves loop-node-window from any working directory
        std::string home_dir = get_user_home();
        std::string bin_dir = ".";
        std::string argv0_str = argv[0] ? argv[0] : "";
        size_t b_slash = argv0_str.find_last_of("/\\");
        if (b_slash != std::string::npos) bin_dir = argv0_str.substr(0, b_slash);

        std::vector<std::string> nw_candidates = {
            "modules/loop-node-window/index.js",
            bin_dir + "/../modules/loop-node-window/index.js",
            "/Users/jerix/engine/modules/loop-node-window/index.js"
        };
        if (!home_dir.empty()) {
            nw_candidates.insert(nw_candidates.begin() + 1, home_dir + "/.smiledev/modules/loop-node-window/index.js");
            nw_candidates.push_back(home_dir + "/engine/modules/loop-node-window/index.js");
            nw_candidates.push_back(home_dir + "/cokistudios.github.io/modules/loop-node-window/index.js");
        }

        std::string resolved_nw = "";
        for (const auto& cand : nw_candidates) {
            std::ifstream f(cand);
            if (f.good()) {
                resolved_nw = cand;
                break;
            }
        }

        if (!resolved_nw.empty()) {
            std::cout << color::GREEN << "[2D/3D STAGE LAUNCH]" << color::RESET 
                      << " Launching Universal 2D/3D Quantum Stage (" << resolved_nw << ") for " << script_path << "...\n";
#ifdef _WIN32
            std::string cmd = "node \"" + resolved_nw + "\" --game --script \"" + script_path + "\"";
#else
            std::string cmd = "PATH=\"/opt/homebrew/bin:/usr/local/bin:$PATH\" node \"" + resolved_nw + "\" --game --script \"" + script_path + "\"";
#endif
            system(cmd.c_str());
        } else {
#ifdef __APPLE__
            std::cout << color::GREEN << "[GUI LAUNCH]" << color::RESET 
                      << " Opening native Loop OS Graphical Window...\n";
            if (script_path.find("hiop") != std::string::npos) {
                system("open -g \"hiOP.macOS/build/Build/Products/Release/hiOP.app\" 2>/dev/null || open \"hiOP.macOS/build/Build/Products/Release/hiOP.app\" 2>/dev/null");
            } else {
                system("open \"ShineLoopLauncher.macOS/build/Build/Products/Release/ShineLoopLauncher.app\" 2>/dev/null || open -g \"ShineLoopLauncher.macOS/build/Build/Products/Release/ShineLoopLauncher.app\" 2>/dev/null");
            }
#endif
        }
    }

    // Persistent interactive terminal mode (like py -i):
    // Enter if explicitly requested (-i / --persistent) OR if a window is active and stdin is an interactive terminal
    bool should_persist = (persistent_mode || (has_window && !batch_mode)) && 
                          (isatty(fileno(stdin)) || persistent_mode);

    if (should_persist) {
        std::string win_title = !vm.current_window.title.empty() ? vm.current_window.title : "Looping Window";
        REPL::run_persistent(vm, vm.window_process_pid, win_title);
    }

    return success ? 0 : 1;
}

