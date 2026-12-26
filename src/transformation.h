#ifndef TRANSFORMATION_H
#define TRANSFORMATION_H
#define IS_TRANSFORMED(ch) (has_any_transformation_flag(ch))

#define NUM_PLR_FLAGS 32
#define TRANSFORMED_NONE 0
#define TRANSFORMED_SSJ1 1
#define TRANSFORMED_SSJ2 2
#define TRANSFORMED_SSJ3 3
#define TRANSFORMED_TRANS5 4
#define TRANSFORMED_UPGRADE5 5
#define TRANSFORMED_UPGRADE6 6
#define TRANSFORMED_SSJG 7
#define TRANSFORMED_SSJB 8
#define TRANSFORMED_SSJU 9

extern struct char_data *character_list;
// SSJ
struct transformation_attributes {
    int flag;
    int max_hit;
    int max_mana;
    int hitroll;
    int damroll;
    int dex;
    int str;
    int rage;
    int max_powerlevel;
};
// Human
struct human_transformation_attributes {
    int flag;
    int max_hit;
    int max_mana;
    int hitroll;
    int damroll;
    int max_powerlevel;
};
// Namek
struct namek_transformation_attributes {
	int flag;
	int max_hit;
	int max_mana;
	int hitroll;
	int damroll;
	int dex;
	int max_powerlevel;
};
// Janemba
struct janemba_transformation_attributes {
	int flag;
	int max_hit;
	int max_mana;
	int hitroll;
	int damroll;
	int dex;
	int max_powerlevel;
};
// Ier
struct icer_transformation_attributes {
    int flag;
    int max_hit;
    int max_mana;
    int hitroll;
    int damroll;
    int dex;
    int max_powerlevel;
};
//extern const char *plr_flags[];
//extern const char *plr_flags[NUM_PLR_FLAGS];
// Add this line in transformation.h
//extern char* print_transformation(struct char_data *ch, char *buf_ptr);

// Function prototypes
void transform(struct char_data *ch, int level, int max_hit, int max_mana, int damroll, int hitroll, int dex, int str, int rage, int max_powerlevel);
void perform_ssj_transform_tick(void);
void perform_ssj_transform_messages(void);
void update_ssj_time(struct char_data *ch, long long now_ms);
void sync_ssj_time(struct char_data *ch);
int append_transformation_mastery(struct char_data *ch, char *output,
                                  size_t size, size_t *used);
void save_form_mastery(struct char_data *ch);
void delete_form_mastery(const char *name, long id);
void perform_ssj_time_update(void);
void cancel_ssj_transform(struct char_data *ch);
void transform_boost(struct char_data *ch, int level, int max_hit, int max_mana, int damroll, int hitroll, int max_powerlevel);
void transform_namek(struct char_data *ch, int level, int max_hit, int max_mana, int damroll, int hitroll, int dex, int max_powerlevel);
void transform_janemba(struct char_data *ch, int level, int max_hit, int max_mana, int damroll, int hitroll, int dex, int max_powerlevel);
void transform_icer(struct char_data *ch, int level, int max_hit, int max_mana, int damroll, int hitroll, int max_powerlevel);
int get_transformed(struct char_data *ch);
int has_any_transformation_flag(struct char_data *ch);
//void remove_transformation(struct char_data *ch);
int can_transform(struct char_data *ch, int flag);
//int GET_TRANSFORMATION_FLAGS(struct char_data *ch);
//const char *transformation_name(int flag);
const char *transformation_name(int flag, struct char_data *ch);
const char *class_transformation_name(int flag, int class);
void perform_ssj3_tick(void);






#endif /* TRANSFORMATION_H */
