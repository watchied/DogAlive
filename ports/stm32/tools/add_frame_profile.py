from pathlib import Path
p=Path("D:/watt/cube/gameboy/Core/Inc/dogalive/src/main.c")
s=p.read_text(encoding="utf-8-sig")
assert "volatile uint32_t perf_frame_ms" not in s
Path("D:/watt/cube/gameboy/Backup/game-main-before-frame-profile.c").write_bytes(p.read_bytes())
s=s.replace("int DogAlive_Run(void)","""/* Last completed frame timings, in milliseconds; inspect with debugger paused. */
volatile uint32_t perf_frame_ms, perf_input_ms, perf_update_ms;
volatile uint32_t perf_audio_ms, perf_draw_ms, perf_present_ms;
volatile uint32_t perf_simulation_steps, perf_frame_count;
int DogAlive_Run(void)""",1)
s=s.replace("        if(menuSliding) {", "        uint32_t profile_input_end = (uint32_t)SDL_GetTicks();\n        if(menuSliding) {",1)
s=s.replace("        bool coffinEncounter=", "        uint32_t profile_update_end = (uint32_t)SDL_GetTicks();\n        bool coffinEncounter=",1)
anchor="        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);"
assert s.count(anchor)==1
s=s.replace(anchor,"        uint32_t profile_audio_end = (uint32_t)SDL_GetTicks();\n"+anchor)
s=s.replace("        SDL_RenderPresent(renderer);", "        uint32_t profile_draw_end = (uint32_t)SDL_GetTicks();\n        SDL_RenderPresent(renderer);\n        uint32_t profile_present_end = (uint32_t)SDL_GetTicks();")
s=s.replace("        if (frameElapsed < 16) SDL_Delay((uint32_t)(16 - frameElapsed));", """        if (frameElapsed < 16) SDL_Delay((uint32_t)(16 - frameElapsed));
        perf_input_ms = profile_input_end - (uint32_t)currentTime;
        perf_update_ms = profile_update_end - profile_input_end;
        perf_audio_ms = profile_audio_end - profile_update_end;
        perf_draw_ms = profile_draw_end - profile_audio_end;
        perf_present_ms = profile_present_end - profile_draw_end;
        perf_frame_ms = (uint32_t)SDL_GetTicks() - (uint32_t)currentTime;
        perf_simulation_steps = simulationSteps;
        perf_frame_count++;
""")
p.write_text(s,encoding="utf-8")
print("Frame profiling installed")
