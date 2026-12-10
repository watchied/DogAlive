#ifndef STORY_CONFIG_H
#define STORY_CONFIG_H
// Opening cutscene: coordinates are player top-left, in world pixels.
#define INTRO_START_X (-16.0f)
#define INTRO_TARGET_X 56.0f
#define INTRO_PLAYER_Y 112.0f
#define INTRO_WALK_SPEED 32.0f
#define INTRO_THOUGHT_TIME 3.0f
#define DOG_HELP_INTERVAL 7.0f
#define DOG_HELP_DAMAGE 30
#define DOG_BODY_SIZE 12.0f
#define DOG_ROAM_SPEED 16.0f
#define DOG_ROAM_RADIUS 58.0f
#define ENDING_WALK_TARGET_X 118.0f // Player center at the marked spot, left of the cave mouth.
#define ENDING_WALK_TARGET_Y 196.0f
#define ENDING_DEATH_TIME 8.0f
#define DOG_SWOOP_TIME 0.65f
#define RESCUE_RESTRAIN_TIME 1.5f
#define RESCUE_CHARGE_TIME 3.5f
#define RESCUE_PARRY_TIME_SCALE 0.3f // Slow motion during the rescue swoop and parry aftermath.
#define RESCUE_PARRY_TIME 0.65f
#define RESCUE_FINISH_TIME 1.0f
#define ENDING_SLIDES_TIME 25.0f
#define ENDING_FADE_TIME 2.0f
#define EPILOGUE_IDLE_TIME 5.0f
#define EPILOGUE_PAN_TIME 4.0f
#define EPILOGUE_WHITE_TIME 3.0f
#define EPILOGUE_DOG_X 84.0f
#define EPILOGUE_DOG_Y 202.0f
#define EPILOGUE_GRAVE_X 102.0f
#define EPILOGUE_GRAVE_Y 192.0f
#endif
