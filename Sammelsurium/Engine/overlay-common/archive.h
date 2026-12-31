#pragma once
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#include <wchar.h>
struct archive; struct archive_entry;
typedef long la_ssize_t; typedef int64_t la_int64_t;
#define ARCHIVE_EOF 1
#define ARCHIVE_OK 0
#define ARCHIVE_EXTRACT_UNLINK 16
#define AE_IFDIR 0040000
#define AE_IFREG 0100000
#define SAM_P(n) static inline struct archive* n(){return NULL;}
#define SAM_R(n) template<class... A> static inline int n(A...){return -30;}
SAM_P(archive_write_new) SAM_P(archive_read_new) SAM_P(archive_read_disk_new) SAM_P(archive_write_disk_new)
static inline struct archive_entry* archive_entry_new(){return NULL;}
static inline const char* archive_error_string(struct archive*){return "unsupported";}
static inline const char* archive_entry_pathname(struct archive_entry*){return "";}
static inline const char* archive_entry_sourcepath(struct archive_entry*){return "";}
static inline const wchar_t* archive_entry_pathname_w(struct archive_entry*){return L"";}
static inline const wchar_t* archive_entry_sourcepath_w(struct archive_entry*){return L"";}
SAM_R(archive_entry_copy_pathname_w) SAM_R(archive_entry_filetype) SAM_R(archive_entry_free) SAM_R(archive_entry_mode) SAM_R(archive_entry_set_gid) SAM_R(archive_entry_set_gname) SAM_R(archive_entry_set_mode) SAM_R(archive_entry_set_pathname) SAM_R(archive_entry_set_uid) SAM_R(archive_entry_set_uname) SAM_R(archive_entry_size)
SAM_R(archive_read_close) SAM_R(archive_read_data_block) SAM_R(archive_read_disk_descend) SAM_R(archive_read_disk_open) SAM_R(archive_read_disk_open_w) SAM_R(archive_read_free) SAM_R(archive_read_next_header) SAM_R(archive_read_next_header2) SAM_R(archive_read_open) SAM_R(archive_read_open_filename) SAM_R(archive_read_open_filename_w) SAM_R(archive_read_support_filter_all) SAM_R(archive_read_support_filter_zstd) SAM_R(archive_read_support_format_all) SAM_R(archive_read_support_format_tar)
SAM_R(archive_write_add_filter_zstd) SAM_R(archive_write_close) SAM_R(archive_write_data) SAM_R(archive_write_data_block) SAM_R(archive_write_disk_set_options) SAM_R(archive_write_finish_entry) SAM_R(archive_write_free) SAM_R(archive_write_header) SAM_R(archive_write_open) SAM_R(archive_write_open_filename) SAM_R(archive_write_open_filename_w) SAM_R(archive_write_set_bytes_per_block) SAM_R(archive_write_set_filter_option) SAM_R(archive_write_set_format_pax_restricted)
