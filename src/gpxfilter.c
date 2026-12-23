/* This file is part of the package gpx_tools
 * - Main source file for gpxfilter tool
 * 
 * gpx_tools is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 3 of the License, or (at your
 * option) any later version.
 * 
 * gpx_tools is distributed in the hope that it will be useful but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 * 
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>
 */
#include "include.h"
#include "ini_settings.h"
#include "mem_str.h"
#include "waypoint.h"


typedef struct app_data 
{
	int diff_min, diff_max;
	int terr_min, terr_max;
	char *sizes;
	char *types;
	SettingsStruct *sizes_map;
	SettingsStruct *types_map;
	FILE *fpout;
} AppData;


void WriteDefaultSizes(SettingsStruct **head)
{
	WriteSetting(head, "Other", "O");
	WriteSetting(head, "Virtual", "V");
	WriteSetting(head, "Large", "L");
	WriteSetting(head, "Regular", "R");
	WriteSetting(head, "Small", "S");
	WriteSetting(head, "Micro", "M");
	WriteSetting(head, "Not chosen", "U");
	WriteSetting(head, "Unknown", "U");
}


void WriteDefaultTypes(SettingsStruct **head)
{
	WriteSetting(head, "Wherigo Cache", "I");
	WriteSetting(head, "Webcam Cache", "W");
	WriteSetting(head, "Virtual Cache", "V");
	WriteSetting(head, "Unknown Cache", "U");
	WriteSetting(head, "Traditional Cache", "T");
	WriteSetting(head, "Project APE Cache", "A");
	WriteSetting(head, "Multi-cache", "M");
	WriteSetting(head, "Mega-Event Cache", "E");
	WriteSetting(head, "Locationless (Reverse) Cache", "L");
	WriteSetting(head, "Letterbox Hybrid", "B");
	WriteSetting(head, "Lost and Found Event Cache", "E");
	WriteSetting(head, "Groundspeak HQ", "H");
	WriteSetting(head, "Groundspeak Block Party", "E");
	WriteSetting(head, "Giga-Event Cache", "E");
	WriteSetting(head, "Geocaching HQ Celebration", "E");
	WriteSetting(head, "Geocaching HQ Block Party", "E");
	WriteSetting(head, "Geocaching HQ", "H");
	WriteSetting(head, "GPS Adventures Exhibit", "E");
	WriteSetting(head, "Event Cache", "E");
	WriteSetting(head, "Earthcache", "G");
	WriteSetting(head, "Community Celebration Event", "E");
	WriteSetting(head, "Cache In Trash Out Event", "C");
	WriteSetting(head, "Benchmark", "X");
}


void WaypointHandler(Waypoint_Info *wpi, void *extra_data)
{
	int i;
	AppData *ad = (AppData *) extra_data;
	char *key = NULL, *value = NULL;

	if (ad->diff_min > 0 || ad->diff_max > 0) 
	{
		i = ChangeToSingleNumber(&(wpi->WaypointXML[wpi->difficulty_off]),
				wpi->difficulty_len);
		if (ad->diff_min && i < ad->diff_min) 
		{
			return;
		}
		if (ad->diff_max && i > ad->diff_max)
		{
			return;
		}
	}
	if (ad->terr_min > 0 || ad->terr_max > 0) 
	{
		i = ChangeToSingleNumber(&(wpi->WaypointXML[wpi->terrain_off]),
				wpi->terrain_len);
		if (ad->terr_min && i < ad->terr_min) 
		{
			return;
		}
		if (ad->terr_max && i > ad->terr_max)
		{
			return;
		}
	}
	if (ad->sizes)
	{
		AppendStringN(&key, &(wpi->WaypointXML[wpi->container_off]),
				wpi->container_len);
		value = GetSetting(ad->sizes_map, key);
		freeMemory((void **) &key);
		if (! value) 
		{
			return;
		}
		i = 0;
		while (ad->sizes[i] != value[0])
		{
			if (ad->sizes[i] == '\0')
			{
				return;
			}
			i ++;
		}
	}
	if (ad->types)
	{
		AppendStringN(&key, &(wpi->WaypointXML[wpi->type2_off]),
				wpi->type2_len);
		value = GetSetting(ad->types_map, key);
		freeMemory((void **) &key);
		if (! value) 
		{
			return;
		}
		i = 0;
		while (ad->types[i] != value[0])
		{
			if (ad->types[i] == '\0')
			{
				return;
			}
			i ++;
		}
	}

	fputs(wpi->WaypointXML, ad->fpout);
}


void NonWaypointHandler(const char *txt, int len, void *extra_data)
{
	char *out = NULL;
	AppData *ad = (AppData *) extra_data;

	AppendStringN(&out, txt, len);
	fputs(out, ad->fpout);
	freeMemory((void **) &out);
}


void FreeAppData(AppData **adp)
{
	AppData *ad = *adp;


	FreeSettings(&(ad->sizes_map));
	FreeSettings(&(ad->types_map));

	freeMemory((void **) &(ad->sizes));
	freeMemory((void **) &(ad->types));
	freeMemory((void **) adp);
}


// Ratings are 1 to 5 in steps of 0.5.  Returns 1 to 9 or 0 if it is invalid.
static int ParseRating(const char *str)
{
	int half;

	if (str[0] < '1' || str[0] > '5')
	{
		return 0;
	}

	half = strcmp(str + 1, ".5") == 0;
	if ((! half && str[1] != '\0' && strcmp(str + 1, ".0") != 0) ||
			(half && str[0] == '5'))
	{
		return 0;
	}

	return (str[0] - '0') * 2 - 1 + half;
}


static char *InvalidRating(const char *argument, const char *rating)
{
	char *errmsg = NULL;

	AppendString(&errmsg, argument);
	AppendString(&errmsg, " \"");
	AppendString(&errmsg, rating);
	AppendString(&errmsg, "\" is not a valid rating.  Use 1 to 5 in steps of 0.5.");

	return errmsg;
}


char *ParseArguments(AppData *ad, int argc, char **argv)
{
	int i;
	char *errmsg = NULL;

	for (i = 3; i < argc; i ++)
	{
		if (strcmp(argv[i], "-mindiff") == 0)
		{
			if (argc <= i + 1) 
			{
				AppendString(&errmsg, "Argument ");
				AppendString(&errmsg, argv[i]);
				AppendString(&errmsg, " requires another argument after it.");
				return errmsg;
			}
			i ++;
			ad->diff_min = ParseRating(argv[i]);
			if (ad->diff_min == 0)
			{
				return InvalidRating(argv[i - 1], argv[i]);
			}
		}
		else if (strcmp(argv[i], "-maxdiff") == 0)
		{
			if (argc <= i + 1) 
			{
				AppendString(&errmsg, "Argument ");
				AppendString(&errmsg, argv[i]);
				AppendString(&errmsg, " requires another argument after it.");
				return errmsg;
			}
			i ++;
			ad->diff_max = ParseRating(argv[i]);
			if (ad->diff_max == 0)
			{
				return InvalidRating(argv[i - 1], argv[i]);
			}
		}
		else if (strcmp(argv[i], "-minterr") == 0)
		{
			if (argc <= i + 1) 
			{
				AppendString(&errmsg, "Argument ");
				AppendString(&errmsg, argv[i]);
				AppendString(&errmsg, " requires another argument after it.");
				return errmsg;
			}
			i ++;
			ad->terr_min = ParseRating(argv[i]);
			if (ad->terr_min == 0)
			{
				return InvalidRating(argv[i - 1], argv[i]);
			}
		}
		else if (strcmp(argv[i], "-maxterr") == 0)
		{
			if (argc <= i + 1) 
			{
				AppendString(&errmsg, "Argument ");
				AppendString(&errmsg, argv[i]);
				AppendString(&errmsg, " requires another argument after it.");
				return errmsg;
			}
			i ++;
			ad->terr_max = ParseRating(argv[i]);
			if (ad->terr_max == 0)
			{
				return InvalidRating(argv[i - 1], argv[i]);
			}
		}
		else if (strcmp(argv[i], "-size") == 0)
		{
			if (argc <= i + 1) 
			{
				AppendString(&errmsg, "Argument ");
				AppendString(&errmsg, argv[i]);
				AppendString(&errmsg, " requires another argument after it.");
				return errmsg;
			}
			i ++;
			freeMemory((void **) &(ad->sizes));
			AppendString(&(ad->sizes), argv[i]);
			UppercaseString(ad->sizes);
		}
		else if (strcmp(argv[i], "-type") == 0)
		{
			if (argc <= i + 1) 
			{
				AppendString(&errmsg, "Argument ");
				AppendString(&errmsg, argv[i]);
				AppendString(&errmsg, " requires another argument after it.");
				return errmsg;
			}
			i ++;
			freeMemory((void **) &(ad->types));
			AppendString(&(ad->types), argv[i]);
			UppercaseString(ad->types);
		}
		else
		{
			AppendString(&errmsg, "Unknown argument:  ");
			AppendString(&errmsg, argv[i]);
			return errmsg;
		}
	}

	return errmsg;
}


int main(int argc, char **argv)
{
	FILE *fpin;
	AppData *ad;
	SettingsStruct *ss;
	char *errmsg, *outfile;

	ad = getMemory(sizeof(AppData));
	WriteDefaultSizes(&(ad->sizes_map));
	WriteDefaultTypes(&(ad->types_map));

	errmsg = ParseArguments(ad, argc, argv);
	if (argc < 3 || errmsg)
	{
		fprintf(stderr, "gpxfilter - Part of %s\n", PACKAGE_STRING);
		if (errmsg != NULL) 
		{
			fprintf(stderr, "%s\n", errmsg);
			freeMemory((void **) &errmsg);
		}
		fprintf(stderr, "Error:  Incorrect arguments\n");
		fprintf(stderr, "    gpxfilter infile.gpx outfile.gpx [filter [filter [...]]]\n");
		fprintf(stderr, "Writes all caches that match all of the listed filters.\n");
		fprintf(stderr, "If either infile.gpx or outfile.gpx is -, stdin or stdout is used instead.\n");
		fprintf(stderr, "\n");
		fprintf(stderr, "Filters:\n");
		fprintf(stderr, "  -mindiff X  Sets the lowest allowed difficulty rating\n");
		fprintf(stderr, "  -maxdiff X  Sets the highest allowed difficulty rating\n");
		fprintf(stderr, "  -minterr X  Sets the lowest allowed terrain rating\n");
		fprintf(stderr, "  -maxterr X  Sets the highest allowed terrain rating\n");
		fprintf(stderr, "              Ratings are 1 to 5 in steps of 0.5\n");
		fprintf(stderr, "  -size X     Sets the list of codes for allowed sizes\n");
		ss = ad->sizes_map;
		while (ss != NULL)
		{
			fprintf(stderr, "      %s = %s\n", ss->value, ss->key_orig);
			ss = ss->next;
		}
		fprintf(stderr, "  -type X     Sets the list of codes for allowed cache types\n");
		ss = ad->types_map;
		while (ss != NULL)
		{
			fprintf(stderr, "      %s = %s\n", ss->value, ss->key_orig);
			ss = ss->next;
		}
		fprintf(stderr, "\n");
		fprintf(stderr, "Example:  Find all caches whose terrains are easy but are difficult hides.\n");
		fprintf(stderr, "Only show traditional and unknown cache types with a container size of\n");
		fprintf(stderr, "micro through large (no virtual, other, or unknown sizes).\n");
		fprintf(stderr, "  gpxfilter caches.gpx easy.gpx -maxterr 2 -mindiff 3.5 -size MSRL -type TU\n");

		FreeAppData(&ad);
		exit(1);
	}

	if (strcmp(argv[1], "-"))
	{
		// File name
		fpin = fopen(argv[1], "r");
		if (! fpin)
		{
			fprintf(stderr, "Error opening input file: %s\n", argv[1]);
			exit(3);
		}
	}
	else
	{
		fpin = stdin;
	}

	outfile = strcmp(argv[2], "-") ? argv[2] : NULL;
	ad->fpout = OpenOutput(outfile);

	fputs("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n", ad->fpout);
	ParseXML(fpin, &WaypointHandler, &NonWaypointHandler, (void *) ad);
	fprintf(ad->fpout, "\n");

	if (fpin != stdin)
	{
		fclose(fpin);
	}

	CloseOutput(ad->fpout, outfile);

	FreeAppData(&ad);

	return 0;
}
