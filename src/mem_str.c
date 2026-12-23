/* This file is part of the package gpx_tools
 * - General memory and string functions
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

// The smallest allocation for a dynamic string
#define STRING_MIN_SIZE 256

// Strings longer than this are refused, which keeps every length and offset
// in the program safely inside of an int.
#define STRING_MAX_LEN (1024 * 1024 * 1024)


// Allocates memory, may exit if memory can not be allocated.
// Also clears out the memory so it is always filled with NULLs.
void *getMemory(size_t size)
{
	void *memptr;

	memptr = calloc(1, size);
	if (! memptr) 
	{
		fprintf(stderr, "Unable to allocate memory!\n");
		exit(20);
	}

	return memptr;
}


// Deallocates memory and sets the memory pointer to NULL.
void freeMemory(void **memory) 
{
	if (*memory == NULL)
	{
		return;
	}

	free(*memory);
	*memory = NULL;
}


// Returns how many bytes are allocated for a dynamic string of this length.
// Sizes double so repeatedly appending to a string is not quadratic.
static size_t StringCapacity(size_t len)
{
	size_t capacity = STRING_MIN_SIZE;

	while (capacity <= len)
	{
		capacity *= 2;
	}

	return capacity;
}


// Appends up to slen bytes of src to dest, whose current length is dlen.
// Returns the new length.  See AppendStringN.
size_t AppendStringAt(char **dest, size_t dlen, const char *src, size_t slen)
{
	const char *end;
	char *newdest;
	size_t capacity;

	if (src == NULL)
	{
		return dlen;
	}

	end = memchr(src, '\0', slen);
	if (end != NULL)
	{
		slen = end - src;
	}

	if (slen > STRING_MAX_LEN || dlen + slen > STRING_MAX_LEN)
	{
		fprintf(stderr, "Element is too large!\n");
		exit(20);
	}

	capacity = StringCapacity(dlen + slen);
	if (*dest == NULL || capacity != StringCapacity(dlen))
	{
		newdest = realloc(*dest, capacity);
		if (! newdest)
		{
			fprintf(stderr, "Unable to allocate memory!\n");
			exit(20);
		}
		*dest = newdest;
	}

	memcpy(*dest + dlen, src, slen);
	(*dest)[dlen + slen] = '\0';

	return dlen + slen;
}


// Dynamically appends slen bytes of src to dest.
// dest must be a dynamically allocated string or NULL to allocate memory.
// If src is NULL, no change is made.  Copying stops at a NUL in src.
// The dest pointer may be changed to a new memory location if it needs
// to be resized.
void AppendStringN(char **dest, const char *src, size_t slen)
{
	AppendStringAt(dest, *dest == NULL ? 0 : strlen(*dest), src, slen);
}


// Appends src to dest - calls AppendStringN
// Returns if src is NULL.
void AppendString(char **dest, const char *src)
{
	if (src == NULL)
		return;

	AppendStringN(dest, src, strlen(src));
}


// Changes a string into lowercase.  Don't pass NULL.
void LowercaseString(char *s)
{
	while (*s != '\0')
	{
		*s = tolower((unsigned char) *s);
		s ++;
	}
}


// Changes a string into uppercase.  Don't pass NULL.
void UppercaseString(char *s)
{
	while (*s != '\0')
	{
		*s = toupper((unsigned char) *s);
		s ++;
	}
}


// Replaces all occurances of "from" with "to" in "where"
// Returns the number of replacements
int StringReplace(char **where, const char *from, const char *to)
{
	char *out = NULL, *start;
	size_t i, fl, tl, out_len = 0;
	int replaced;

	if (*where == NULL)
	{
		return 0;
	}

	fl = strlen(from);
	tl = strlen(to);
	start = *where;
	replaced = 0;
	i = 0;

	while (start[i] != '\0')
	{
		if (start[i] == *from && strncmp(&(start[i]), from, fl) == 0)
		{
			// Found the string.
			out_len = AppendStringAt(&out, out_len, start, i);
			out_len = AppendStringAt(&out, out_len, to, tl);
			start += i + fl;
			i = 0;
			replaced ++;
		}
		else
		{
			i ++;
		}
	}

	if (replaced == 0)
	{
		return 0;
	}

	AppendStringAt(&out, out_len, start, i);
	freeMemory((void **) where);
	*where = out;

	return replaced;
}


// Strings to encode/decode in HTML
// "&" must be first when escaping and last when unescaping
static char *HTMLEscaped[] = { "&amp;", "&lt;", "&gt;", 
	"&quot;", "&apos;", "" };
static char *HTMLUnescaped[] = { "&", "<", ">", 
	"\"", "'", "" };

// Takes the dynamic string s and escapes HTML for XML
// s will be changed to the new string pointer if a change needed to
// be made.
void HTMLEscapeString(char **s)
{
	int i;

	for (i = 0; HTMLUnescaped[i][0] != '\0'; i ++)
	{
		StringReplace(s, HTMLUnescaped[i], HTMLEscaped[i]);
	}   
}


// Converts whitespace that an XML parser would otherwise turn into plain
// spaces when it is inside of an attribute.
void HTMLEscapeAttribute(char **s)
{
	HTMLEscapeString(s);
	StringReplace(s, "\t", "&#9;");
	StringReplace(s, "\n", "&#10;");
	StringReplace(s, "\r", "&#13;");
}


// The opposite of HTMLEscapeString.
// s will be changed to the new string pointer if a change needed to
// be made.
void HTMLUnescapeString(char **s)
{
	int i;

	for (i = 4; i >= 0; i --)
	{
		StringReplace(s, HTMLEscaped[i], HTMLUnescaped[i]);
	}
}


// Attempts to resize a string so it fits into a specified size.
// Takes in a string that has 0xFF as a delimiter surrounding areas that
// can be shrunk.  Working from the end of the string, the sections are
// shrunk down to as little as one character.
// If * is the delimiter, here are some examples with a max length of 10:
// abcde*FGHIJKLMN*    -> abcdeFGHIJ
// abc*DEFG*hijk*LMNO* -> abcDEhijkL
// abc*DEFG*hijkl      -> abcDEFhijkl
void AutoSizeString(char *s, int max)
{
	char *s2 = s;
	int len = 0, i = 0, in_auto = 0;

	// Count the length of the string excluding the special markers
	while (*s2 != '\0')
	{
		if ((unsigned char) *s2 != 0xFF) 
		{
			len ++;
		}
		s2 ++;
		i ++;
	}

	// If there are no special characters, we are done.
	if (i == len) 
	{
		return;
	}

	// Adjust lengths, keeping a minimum of one character
	while (i && len > max)
	{
		i --;
		if (in_auto)
		{
			if ((unsigned char) s[i] == 0xFF)
			{
				in_auto = 0;
			}
			else if (i > 0 && (unsigned char) s[i - 1] != 0xFF)
			{
				s[i] = 0xFF;
				len --;
			}
		}
		else
		{
			if ((unsigned char) s[i] == 0xFF)
			{
				in_auto = 1;
			}
		}
	}

	// Remove special markers
	s2 = s;
	while (*s2 != '\0')
	{
		if ((unsigned char ) *s2 != 0xFF)
		{
			*s = *s2;
			s ++;
		}
		s2 ++;
	}
	*s = *s2;
}


// Returns the length of the valid XML character at s or 0 if it is invalid.
static int XMLCharLength(const unsigned char *s)
{
	unsigned long c;
	int i, len;

	if (s[0] < 0x80)
	{
		return s[0] >= ' ' || s[0] == '\t' || s[0] == '\r' || s[0] == '\n';
	}

	if (s[0] >= 0xC2 && s[0] <= 0xDF)
	{
		len = 2;
		c = s[0] & 0x1F;
	}
	else if (s[0] >= 0xE0 && s[0] <= 0xEF)
	{
		len = 3;
		c = s[0] & 0x0F;
	}
	else if (s[0] >= 0xF0 && s[0] <= 0xF4)
	{
		len = 4;
		c = s[0] & 0x07;
	}
	else
	{
		return 0;
	}

	for (i = 1; i < len; i ++)
	{
		// This also stops at the end of the string
		if ((s[i] & 0xC0) != 0x80)
		{
			return 0;
		}
		c = (c << 6) | (s[i] & 0x3F);
	}

	if ((len == 3 && c < 0x800) || (len == 4 && c < 0x10000) ||
			(c >= 0xD800 && c <= 0xDFFF) || c == 0xFFFE || c == 0xFFFF ||
			c > 0x10FFFF)
	{
		return 0;
	}

	return len;
}


// Removes everything that is not allowed in a UTF-8 XML file, such as
// characters that were cut in half.  Don't pass NULL.
void CleanXMLString(char *s)
{
	char *out = s;
	int len;

	while (*s != '\0')
	{
		len = XMLCharLength((unsigned char *) s);
		if (len == 0)
		{
			s ++;
		}
		while (len > 0)
		{
			*out = *s;
			out ++;
			s ++;
			len --;
		}
	}
	*out = '\0';
}


// Parses a decimal number.  Returns 0 if there isn't one.
double ParseNumber(const char *s)
{
	const char *digits;

	while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n')
	{
		s ++;
	}

	// strtod also accepts "nan", "inf" and hexadecimal
	digits = s;
	if (*digits == '-' || *digits == '+')
	{
		digits ++;
	}
	if ((*digits != '.' && (*digits < '0' || *digits > '9')) ||
			(digits[0] == '0' && (digits[1] == 'x' || digits[1] == 'X')))
	{
		return 0;
	}

	return strtod(s, NULL);
}
