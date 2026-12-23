/* This file is part of the package gpx_tools
 * - Common code to read the waypoints from the GPX file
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
#include "mem_str.h"
#include "waypoint.h"

#define XML_CHUNK_SIZE 4096

// The deepest tag of interest is wpt/cache/logs/log/type
#define MAX_TAG_DEPTH 5

static int XML_Newline_Type = 0;


// Adds to the end of the waypoint's XML
static void AppendWaypointXML(Waypoint_Info *wpi, const char *str)
{
	wpi->xml_len = AppendStringAt(&(wpi->WaypointXML), wpi->xml_len, str,
			strlen(str));
}


// Remembers where the text of a tag starts and counts its length.  When a tag
// is repeated, the last one wins.
static void StartText(Waypoint_Info *wpi, int *off, int *len)
{
	*off = wpi->xml_len;
	*len = 0;
	wpi->len_ptr = len;
}


void Waypoint_XML_Start(void *data, const char *el, const char **attr)
{
	Waypoint_Parser *wpp = (Waypoint_Parser *) data;
	Waypoint_Info *wpi;
	double id;
	int i;
	char *output = NULL, *value = NULL;

	// Reconstruct the tag
	DEBUG("Waypoint XML Start (start)");
	AppendString(&output, "<");
	AppendString(&output, (const char *) el);
	for (i = 0; attr[i]; i += 2)
	{
		AppendString(&output, " ");
		AppendString(&output, (const char *) attr[i]);
		AppendString(&output, "=\"");
		AppendString(&value, (const char *) attr[i + 1]);
		HTMLEscapeAttribute(&value);
		AppendString(&output, value);
		freeMemory((void **) &value);
		AppendString(&output, "\"");
	}
	AppendString(&output, ">");

	if (wpp->wpi == (Waypoint_Info *) NULL)
	{
		// We are not in a wpt tag
		if (strcmp(el, "wpt") == 0)
		{
			// Opening wpt tag
			wpp->wpi = (Waypoint_Info *) getMemory(sizeof(Waypoint_Info));
			AppendWaypointXML(wpp->wpi, output);
			freeMemory((void **) &output);
			AppendString(&(wpp->wpi->TagStack), el);
			wpp->wpi->depth = 1;
			for (i = 0; attr[i]; i += 2)
			{
				if (strcmp(attr[i], "lat") == 0) 
				{
					wpp->wpi->lat = ParseNumber(attr[i + 1]);
				}
				else if (strcmp(attr[i], "lon") == 0)
				{
					wpp->wpi->lon = ParseNumber(attr[i + 1]);
				}
			}
			DEBUG("Waypoint XML Start (end)");
			return;
		}
		else
		{
			if (wpp->NonWaypoint != NULL) 
			{
				(*(wpp->NonWaypoint))(output, strlen(output), wpp->extra_data);
			}

			freeMemory((void **) &output);
			DEBUG("Waypoint XML Start (end)");
			return;
		}
	}

	wpi = wpp->wpi;

	AppendWaypointXML(wpi, output);
	freeMemory((void **) &output);

	// Only text directly inside of a tag is part of its value
	wpi->len_ptr = NULL;
	wpi->in_log_type_tag = 0;

	wpi->depth ++;
	if (wpi->depth > MAX_TAG_DEPTH)
	{
		return;
	}

	AppendString(&(wpi->TagStack), " ");
	AppendString(&(wpi->TagStack), el);

	DEBUG(wpi->TagStack);
	if (strcmp(wpi->TagStack, "wpt name") == 0)
	{
		StartText(wpi, &(wpi->name_off), &(wpi->name_len));
	}
	else if (strcmp(wpi->TagStack, "wpt desc") == 0)
	{
		StartText(wpi, &(wpi->desc_off), &(wpi->desc_len));
	}
	else if (strcmp(wpi->TagStack, "wpt urlname") == 0)
	{
		StartText(wpi, &(wpi->urlname_off), &(wpi->urlname_len));
	}
	else if (strcmp(wpi->TagStack, "wpt sym") == 0)
	{
		StartText(wpi, &(wpi->sym_off), &(wpi->sym_len));
	}
	else if (strcmp(wpi->TagStack, "wpt type") == 0)
	{
		StartText(wpi, &(wpi->type_off), &(wpi->type_len));
	}
	else if (strcmp(wpi->TagStack, "wpt groundspeak:cache") == 0)
	{
		for (i = 0; attr[i]; i += 2)
		{
			if (strcmp(attr[i], "available") == 0)
			{
				if (attr[i + 1][0] == 'T' || attr[i + 1][0] == 't')
				{
					wpi->available = 1;
				}
			}
			else if (strcmp(attr[i], "archived") == 0)
			{
				if (attr[i + 1][0] == 'T' || attr[i + 1][0] == 't')
				{
					wpi->archived = 1;
				}
			}
			else if (strcmp(attr[i], "id") == 0)
			{
				id = ParseNumber(attr[i + 1]);
				if (id > INT_MIN && id < INT_MAX)
				{
					wpi->id = (int) id;
				}
			}
		}
	}
	else if (strcmp(wpi->TagStack, "wpt groundspeak:cache groundspeak:name") == 0)
	{
		StartText(wpi, &(wpi->gcname_off), &(wpi->gcname_len));
	}
	else if (strcmp(wpi->TagStack, "wpt groundspeak:cache groundspeak:placed_by") == 0)
	{
		StartText(wpi, &(wpi->placedBy_off), &(wpi->placedBy_len));
	}
	else if (strcmp(wpi->TagStack, "wpt groundspeak:cache groundspeak:owner") == 0)
	{
		StartText(wpi, &(wpi->owner_off), &(wpi->owner_len));
	}
	else if (strcmp(wpi->TagStack, "wpt groundspeak:cache groundspeak:type") == 0)
	{
		StartText(wpi, &(wpi->type2_off), &(wpi->type2_len));
	}
	else if (strcmp(wpi->TagStack, "wpt groundspeak:cache groundspeak:container") == 0)
	{
		StartText(wpi, &(wpi->container_off), &(wpi->container_len));
	}
	else if (strcmp(wpi->TagStack, "wpt groundspeak:cache groundspeak:difficulty") == 0)
	{
		StartText(wpi, &(wpi->difficulty_off), &(wpi->difficulty_len));
	}
	else if (strcmp(wpi->TagStack, "wpt groundspeak:cache groundspeak:terrain") == 0)
	{
		StartText(wpi, &(wpi->terrain_off), &(wpi->terrain_len));
	}
	else if (strcmp(wpi->TagStack, "wpt groundspeak:cache groundspeak:encoded_hints") == 0)
	{
		StartText(wpi, &(wpi->hints_off), &(wpi->hints_len));
	}
	else if (strcmp(wpi->TagStack, "wpt groundspeak:cache groundspeak:logs groundspeak:log groundspeak:type") == 0)
	{
		wpi->in_log_type_tag = 1;
	}
	else if (strcmp(wpi->TagStack, "wpt groundspeak:cache groundspeak:travelbugs groundspeak:travelbug") == 0)
	{
		wpi->bugs ++;
	}

	DEBUG("Waypoint XML Start (end)");
}


void Waypoint_XML_End(void *data, const char *el) 
{
	Waypoint_Parser *wpp = (Waypoint_Parser *) data;
	char *output = NULL;
	int i;

	DEBUG("Waypoint XML End (start)");
	AppendString(&output, "</");
	AppendString(&output, el);
	AppendString(&output, ">");

	if (wpp->wpi == NULL)
	{
		if (wpp->NonWaypoint != NULL)
		{
			(*(wpp->NonWaypoint))(output, strlen(output), wpp->extra_data);
		}

		freeMemory((void **) &output);
		DEBUG("Waypoint XML End (end)");
		return;
	}

	AppendWaypointXML(wpp->wpi, output);
	freeMemory((void **) &output);
	wpp->wpi->len_ptr = NULL;
	wpp->wpi->in_log_type_tag = 0;

	wpp->wpi->depth --;
	if (wpp->wpi->depth >= MAX_TAG_DEPTH)
	{
		return;
	}

	i = strlen(wpp->wpi->TagStack) - 1;
	while (wpp->wpi->TagStack[i] != ' ' && i > 0)
	{
		i --;
	}
	wpp->wpi->TagStack[i] = '\0';
	if (i == 0)
	{
		// Finished with wpt tag
		if (wpp->Waypoint != NULL) 
		{
			(*(wpp->Waypoint))(wpp->wpi, wpp->extra_data);
		}

		freeMemory((void **) &(wpp->wpi->WaypointXML));
		freeMemory((void **) &(wpp->wpi->logSummary));
		freeMemory((void **) &(wpp->wpi->TagStack));
		freeMemory((void **) &(wpp->wpi));
	}
	DEBUG("Waypoint XML End (end)");
}


void Waypoint_XML_Char(void *data, const char *txt, int txtlen)
{
	Waypoint_Parser *wpp = (Waypoint_Parser *) data;
	int i;
	char *output = NULL;

	if (! wpp->wpi) 
	{
		if (wpp->NonWaypoint != NULL) 
		{
			AppendStringN(&output, txt, txtlen);
			HTMLEscapeString(&output);
			(*(wpp->NonWaypoint))(output, strlen(output), wpp->extra_data);
			freeMemory((void **) &output);
		}

		return;
	}

	if (wpp->wpi->in_log_type_tag)
	{
		for (i = 0; i < txtlen && wpp->wpi->in_log_type_tag; i ++)
		{
			if (txt[i] != '\0' && txt[i] != ' ' && txt[i] != '\t' &&
					txt[i] != '\r' && txt[i] != '\n')
			{
				AppendStringN(&(wpp->wpi->logSummary), &(txt[i]), 1);
				wpp->wpi->in_log_type_tag = 0;
			}
		}
	}

	// Send to waypoint buffer
	AppendStringN(&output, txt, txtlen);
	HTMLEscapeString(&output);
	AppendWaypointXML(wpp->wpi, output);
	if (wpp->wpi->len_ptr) 
	{
		*(wpp->wpi->len_ptr) += strlen(output);
	}
	freeMemory((void **) &output);
}


// Try to auto-detect the newline type.  Only the first newline matters.
static void DetectNewline(const char *buffer, int len)
{
	static int seen_cr = 0;
	int i;

	for (i = 0; i < len && XML_Newline_Type == 0; i ++)
	{
		if (buffer[i] == '\n')
		{
			XML_Newline_Type = seen_cr ? 3 : 2;
		}
		else if (seen_cr && buffer[i] != '\0')
		{
			XML_Newline_Type = 1;
		}
		else if (buffer[i] == '\r')
		{
			seen_cr = 1;
		}
	}
}


void ParseXML(FILE *fp, WaypointFunc wp_func, NonWaypointFunc nonwp_func,
		void *extra_data)
{
	Waypoint_Parser *wpp;
	char *buffer;
	int len;

	wpp = getMemory(sizeof(Waypoint_Parser));

	wpp->parser = XML_ParserCreate(NULL);
	if (! wpp->parser)
	{
		fprintf(stderr, "Could not allocate memory for parser\n");
		exit(2);
	}
	wpp->Waypoint = wp_func;
	wpp->NonWaypoint = nonwp_func;
	wpp->extra_data = extra_data;

	XML_SetUserData(wpp->parser, (void *) wpp);
	XML_SetElementHandler(wpp->parser, Waypoint_XML_Start, Waypoint_XML_End);
	XML_SetCharacterDataHandler(wpp->parser, Waypoint_XML_Char);

	while (! feof(fp))
	{
		buffer = XML_GetBuffer(wpp->parser, XML_CHUNK_SIZE);

		if (! buffer) 
		{
			fprintf(stderr, "Ran out of memory for parse buffer!\n");
			exit(4);
		}

		len = fread(buffer, 1, XML_CHUNK_SIZE, fp);
		if (ferror(fp))
		{
			fprintf(stderr, "Read error\n");
			exit(5);
		}

		DetectNewline(buffer, len);

		if (! XML_ParseBuffer(wpp->parser, len, feof(fp)))
		{
			fprintf(stderr, "Parse error at line %ld:\n%s\n",
					(long) XML_GetCurrentLineNumber(wpp->parser),
					XML_ErrorString(XML_GetErrorCode(wpp->parser)));
			exit(6);
		}
	}

	XML_ParserFree(wpp->parser);
	freeMemory((void **) &wpp);
}


// offset and len descripe what is going away
// Does nothing if str == NULL
void SwapWaypointString(Waypoint_Info *wpi, int offset, int len, char *str)
{
	char *newXML = NULL;
	int lendiff;

	if (str == NULL)
	{
		return;
	}

	lendiff = strlen(str) - len;

	AppendStringN(&newXML, wpi->WaypointXML, offset);
	AppendString(&newXML, str);
	AppendString(&newXML, &(wpi->WaypointXML[offset + len]));

	freeMemory((void **) &(wpi->WaypointXML));
	wpi->WaypointXML = newXML;
	wpi->xml_len = strlen(newXML);
	newXML = NULL;

	if (wpi->name_off > offset)
	{
		wpi->name_off += lendiff;
	}
	if (wpi->desc_off > offset)
	{
		wpi->desc_off += lendiff;
	}
	if (wpi->gcname_off > offset)
	{
		wpi->gcname_off += lendiff;
	}
	if (wpi->urlname_off > offset)
	{
		wpi->urlname_off += lendiff;
	}
	if (wpi->sym_off > offset)
	{
		wpi->sym_off += lendiff;
	}
	if (wpi->type_off > offset)
	{
		wpi->type_off += lendiff;
	}
	if (wpi->placedBy_off > offset)
	{
		wpi->placedBy_off += lendiff;
	}
	if (wpi->owner_off > offset)
	{
		wpi->owner_off += lendiff;
	}
	if (wpi->type2_off > offset)
	{
		wpi->type2_off += lendiff;
	}
	if (wpi->container_off > offset)
	{
		wpi->container_off += lendiff;
	}
	if (wpi->difficulty_off > offset)
	{
		wpi->difficulty_off += lendiff;
	}
	if (wpi->terrain_off > offset)
	{
		wpi->terrain_off += lendiff;
	}
	if (wpi->hints_off > offset)
	{
		wpi->hints_off += lendiff;
	}
}


// dest = dynamic string
int ChangeToSingleNumber(char *source, int slen)
{
	int num = 0;

	if (slen >= 1 && source[0] >= '1' && source[0] <= '5')
	{
		num = *source - '0';
		num *= 2;
		num --;

		if (slen == 3 && source[0] != '5' && source[1] == '.' && 
				source[2] == '5') 
		{
			num ++;
		}
	}

	return num;
}


// Returns the newline character as detected from the first line in the
// XML file
char *GetXMLNewline(void)
{
	if (XML_Newline_Type == 2)
	{
		return "\n";
	}

	if (XML_Newline_Type == 1)
	{
		return "\r";
	}

	return "\r\n";
}


// Opens a file for output or uses stdout when filename is NULL.
// Files are not touched until CloseOutput, so it is safe to write to the same
// file that is being read, and a failure will leave the old file intact.
FILE *OpenOutput(const char *filename)
{
	FILE *fp;

	if (filename == NULL)
	{
		return stdout;
	}

	fp = tmpfile();
	if (! fp)
	{
		fprintf(stderr, "Error creating temporary file\n");
		exit(4);
	}

	return fp;
}


// Finishes writing the output.  Exits if anything could not be written.
void CloseOutput(FILE *fp, const char *filename)
{
	FILE *out;
	char buffer[4096];
	size_t len;

	if (fflush(fp) != 0 || ferror(fp))
	{
		fprintf(stderr, "Write error\n");
		exit(4);
	}

	if (filename == NULL)
	{
		return;
	}

	rewind(fp);
	out = fopen(filename, "w");
	if (! out)
	{
		fprintf(stderr, "Error opening output file: %s\n", filename);
		exit(4);
	}

	while ((len = fread(buffer, 1, sizeof(buffer), fp)) > 0)
	{
		if (fwrite(buffer, 1, len, out) != len)
		{
			break;
		}
	}

	if (ferror(fp) || ferror(out) || fclose(out) != 0)
	{
		fprintf(stderr, "Error writing output file: %s\n", filename);
		exit(4);
	}

	fclose(fp);
}
