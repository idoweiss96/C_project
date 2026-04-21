================================================================================
                    אסמבלר - קורס תכנות מערכות (20465)
================================================================================

תיאור הפרויקט
--------------
זהו אסמבלר לשפת האסמבלי של המחשב הבדיוני בקורס. האסמבלר מקבל קובץ מקור (.as),
מרחיב מאקרו, בונה טבלת סמלים, ומפיק את קבצי הפלט: .ob, .ent, .ext

Pipeline (זרימת העיבוד)
-----------------------
1. Pre-Assembler: קורא את קובץ ה-.as, מרחיב מאקרו (mcro...mcroend), כותב .am
2. First Pass: קורא את קובץ ה-.am, בונה טבלת סמלים, מעדכן IC ו-DC
3. Second Pass: קורא שוב את ה-.am, מקודד הוראות ונתונים, כותב .ob, .ent, .ext

קמפילציה
---------
דרישות: gcc (עם תמיכה ב-ANSI C)

בעזרת gcc ישירות:
  gcc -Wall -ansi -pedantic -o assembler main.c pre_assembler.c first_pass.c second_pass.c symbol_table.c utils.c -I.

בעזרת Makefile (אם קיים):
  make

הרצה
-----
  assembler <קובץ.as> [קובץ2.as ...]

דוגמה (מתיקיית tests):
  assembler tests/input
  assembler tests/complex.as

או עם מספר קבצים:
  assembler file1.as file2.as file3.as

קבצי פלט
---------
לכל קובץ מקור מופקים:
  - <בסיס>.ob  - קובץ אובייקט (קוד ונתונים מקודדים)
  - <בסיס>.ent - רשימת Entry (רק אם יש .entry בקוד)
  - <בסיס>.ext - רשימת Externals (רק אם יש שימוש ב-.extern)

מבנה הקבצים
------------
  main.c          - נקודת כניסה, מפעיל את ה-Pipeline
  pre_assembler.c - הרחבת מאקרו, יצירת .am
  first_pass.c    - מעבר ראשון, בניית טבלת סמלים
  second_pass.c   - מעבר שני, קידוד ויצירת קבצי פלט
  symbol_table.c  - טבלת סמלים (רשימה מקושרת)
  utils.c         - פונקציות עזר (פרסור, tokens)

  constants.h     - קבועים (IC_INIT, MAX_LINE_LEN וכו')
  types.h         - טיפוסים (symbol_attribute)
  pre_assembler.h, first_pass.h, second_pass.h, symbol_table.h, utils.h

  tests/          - תיקיית דוגמאות (input.as, complex.as)

הערות טכניות
-------------
- התקן: ANSI C (הערות /* */ בלבד)
- שחרור זיכרון: כל malloc מקבל free מתאים
- דגלי קומפילציה: -Wall -ansi -pedantic

================================================================================
