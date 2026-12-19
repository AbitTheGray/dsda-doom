// SPDX-License-Identifier: GPL-2.0-or-later

// DESCRIPTION:
//	DSDA zipfile support using libzip

#include <stdio.h>
#include <zip.h>

#include "i_system.hpp"
#include "lprintf.hpp"
#include "m_file.hpp"
#include "z_zone.hpp"

#include "dsda/utility.hpp"
#include "dsda/zipfile.hpp"

static char** temp_dirs;

// The most bytes one archive may decompress to (1 GB), so a zip bomb cannot fill the disk.
static constexpr zip_uint64_t UnzippedBytesLimit = 1'000'000'000;

static zip_uint64_t total_bytes_read;

// How many bytes are copied out of an archive at a time.
static constexpr uint32_t ZipChunkSize = 4 * 1024;

static void dsda_WriteContentToFile(zip_file_t* input_file, FILE* dest_file, zip_uint64_t data_size)
{
	byte buffer[ZipChunkSize];

	while(data_size != 0)
	{
		zip_uint64_t chunk_size;
		zip_int64_t bytes_read;

		chunk_size = MIN(data_size, ZipChunkSize);
		bytes_read = zip_fread(input_file, buffer, chunk_size);
		if(bytes_read == -1)
			Log::Fatal("dsda_WriteContentToFile: Unable to read data from archive.");

		if(fwrite(buffer, sizeof(char), bytes_read, dest_file) != bytes_read)
			Log::Fatal("dsda_WriteContentToFile: Failed to write data to file.");

		data_size -= bytes_read;
		total_bytes_read += bytes_read;
		if(total_bytes_read >= UnzippedBytesLimit)
			Log::Fatal("dsda_WriteContentToFile: Too much data to decompress.");
	}
}

static void dsda_WriteZippedFilesToDest(zip_t* archive, const char* destination_directory)
{
	zip_int64_t i;

	for(i = 0; i < zip_get_num_entries(archive, ZIP_FL_UNCHANGED); i++)
	{
		dsda_string_t full_path;
		zip_file_t* zipped_file;
		zip_stat_t stat;
		FILE* dest_file;
		const char* file_name = dsda_BaseName(zip_get_name(archive, i, ZIP_FL_UNCHANGED));

		/* Intermediate directories have a trailing '/', so their base name is empty */
		if(*file_name == '\0')
		{
			continue;
		}

		dsda_StringPrintF(&full_path, "%s/%s", destination_directory, file_name);

		zip_stat_index(archive, i, ZIP_FL_UNCHANGED, &stat);
		if((stat.valid & ZIP_STAT_SIZE) == 0)
			Log::Fatal("dsda_WriteZippedFilesToDest: Failed to read size of zipped file {}.", file_name);

		zipped_file = zip_fopen_index(archive, i, ZIP_FL_UNCHANGED);
		if(zipped_file == nullptr)
			Log::Fatal("dsda_WriteZippedFilesToDest: Failed to open zipped file {}.", file_name);

		dest_file = M_OpenFile(full_path.string, "wb");
		if(dest_file == nullptr)
			Log::Fatal("dsda_WriteZippedFilesToDest: Failed to open destination file {}.", full_path.string);

		dsda_WriteContentToFile(zipped_file, dest_file, stat.size);

		zip_fclose(zipped_file);
		fclose(dest_file);
		dsda_FreeString(&full_path);
	}
}

static void dsda_UnzipFileToDestination(const char* zipped_file_name, const char* destination_directory)
{
	int error_code;
	zip_t* archive_handle;

	total_bytes_read = 0;
	archive_handle = zip_open(zipped_file_name, ZIP_RDONLY, &error_code);
	if(archive_handle == nullptr)
	{
		zip_error_t error;
		zip_error_init_with_code(&error, error_code);
		Log::Fatal("dsda_UnzipFileToDestination: Unable to open {}: {}.\n", zipped_file_name, zip_error_strerror(&error));
	}

	dsda_WriteZippedFilesToDest(archive_handle, destination_directory);

	zip_close(archive_handle);
}

const char* dsda_UnzipFile(const char* zipped_file_name)
{
	dsda_string_t temporary_directory;
	static unsigned int file_counter = 0;

	dsda_StringPrintF(&temporary_directory, "%s/%u-%s", I_GetTempDir(), file_counter, dsda_BaseName(zipped_file_name));
	if(M_IsDir(temporary_directory.string))
		if(!M_RemoveFilesAtPath(temporary_directory.string))
			Log::Fatal("dsda_UnzipFile: unable to clear tempdir {}\n", temporary_directory.string);
	M_MakeDir(temporary_directory.string, true);

	dsda_UnzipFileToDestination(zipped_file_name, temporary_directory.string);

	temp_dirs = static_cast<char**>(Z_Realloc(temp_dirs, (file_counter + 2) * sizeof(*temp_dirs)));
	temp_dirs[file_counter] = temporary_directory.string;
	temp_dirs[file_counter + 1] = nullptr;
	file_counter++;

	return temporary_directory.string;
}

const char* dsda_ReadUnzippedFile(const char* zipped_file_name)
{
	dsda_string_t temporary_directory;
	static unsigned int file_counter = 0;

	dsda_StringPrintF(&temporary_directory, "%s/%u-%s", I_GetTempDir(), file_counter, dsda_BaseName(zipped_file_name));

	temp_dirs = static_cast<char**>(Z_Realloc(temp_dirs, (file_counter + 2) * sizeof(*temp_dirs)));
	temp_dirs[file_counter] = temporary_directory.string;
	temp_dirs[file_counter + 1] = nullptr;
	file_counter++;

	return temporary_directory.string;
}

void dsda_CleanZipTempDirs()
{
	int i;

	if(temp_dirs == nullptr)
		return;

	for(i = 0; temp_dirs[i] != nullptr; i++)
	{
		M_RemoveFilesAtPath(temp_dirs[i]);
		M_remove(temp_dirs[i]);
		Z_Free(temp_dirs[i]);
	}
	Z_Free(temp_dirs);
}
