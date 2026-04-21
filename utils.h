#ifndef UTILS_H
#define UTILS_H

void trim_whitespace(char *str);
void strip_cr(char *str);
char *skip_whitespace(char *str);
int is_empty_line(const char *str);
int is_comment_line(const char *str);
int get_token(char **pp, char *buf, int buf_size);
int get_first_token_str(const char *line, char *buf, int buf_size);
int parse_data_values(const char *text, int *out_vals, int max_vals, int *out_count);
int parse_operand_tokens(const char *text, char *out_buf, int max_tokens, int token_size, int *out_count);

#endif