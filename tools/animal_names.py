#!/usr/bin/env python3
"""Makes src/gr_anames.inc, the animal names, and checks every name list in the game for words that do not suit a classroom."""
import re, sys
OLD_ENGLISH = """Alaric Aldous Aldred Aldwin Alfred Alfric Alvin Alwin Athelstan Audrey Baldwin Bede Bertha Cedric Cenric Cuthbert Cwen Dunstan Eadric Eadwin
Edgar Edgiva Edith Edlyn Edmund Edred Edric Edward Edwin Edwina Edwy Egbert Elfreda Elfric Elfrida Elswyth Elwin Emma Ethel Ethelred Garrick Godric Godwin Goldwin
Hilda Leofric Leofwin Merewin Mildred Odelina Osbert Osric Oswin Oswy Radella Redwald Rowena Sunniva Swithin Wilfred Wilfrid Winifred Wulfric Wystan Wynn Aldith Ardith
Kendra Orrick Selwyn Thurston Tilda Wymond Eadgyth Eadlin Elvina Freya Hertha Kenelm Kenric Sigrid Wilona"""
VICTORIAN = """Ada Adelaide Adeline Agatha Albert Alberta Alma Algernon Alfreda Alonzo Ambrose Amelia Archibald Arthur Augusta Barnabas Basil Beatrice Bertie Blanche Caroline
Cecil Cecilia Charlotte Clarissa Claude Clement Clementine Constance Cora Cordelia Cornelia Della Dorothea Dudley Ebenezer Edwin Effie Eleanor Eliza Elspeth Emeline
Emmeline Ernestine Estelle Esther Eugene Eugenia Eva Evangeline Ferdinand Flora Francis Frederick Georgiana Geraldine Gertrude Gladys Gwendolyn Harriet Henrietta Hester
Hettie Hiram Horatio Hubert Hugo Imogen Isadora Jemima Josephine Josiah Lavinia Leander Lenora Leonora Letitia Lillian Louisa Lucinda Lucius Luther Mamie Marmaduke Matilda
Maude Maxwell Millicent Minerva Minnie Montague Muriel Nathaniel Nora Octavia Octavius Ophelia Orville Oscar Pearlie Phileas Phineas Phoebe Philippa Prudence Reginald Rosalind
Rosamund Roscoe Rosetta Rufus Rutherford Sebastian Silas Sophronia Sylvester Temperance Thaddeus Theodora Theodosia Thomasina Tobias Ulysses Verity Victoria Viola
Wallace Wilhelm Winthrop Zebulon Zachary Zelda"""
STANDARD = """Aaron Abby Abigail Adam Adrian Aidan Alan Alana Albie Alec Alex Alexa Alexander Alexandra Alexis Alfie Alice Alicia Alison Allan Allen Allison Alyssa Amanda Amber Amy
Andrea Andrew Andy Angela Angie Anita Ann Anna Annabelle Anne Annette Annie Anthony April Ariel Arlene Arnold Ashley Ashton Aubrey Austin Ava Avery Bailey Barbara Barney
Barry Becky Belinda Bella Benjamin Benny Bernard Bernice Bert Beth Bethany Betsy Betty Beverly Bill Billie Billy Blake Bobby Bonnie Brad Bradley Brandon Brenda Brendan Brent
Brett Brian Bridget Britney Brooke Bruce Bryan Bryce Caitlin Caleb Calvin Cameron Candace Carl Carla Carlton Carly Carmen Carol Carole Carolyn Carrie Carson Casey Cassie
Catherine Cathy Chandler Charlene Charles Charlie Chase Chelsea Cheryl Chloe Chris Christina Christine Christopher Cindy Claire Clara Clark Clay Clayton Cliff Clifford Clint
Clinton Clyde Cody Colin Colleen Connie Connor Corey Courtney Craig Crystal Curtis Cynthia Daisy Dale Damon Dan Dana Daniel Danielle Danny Daphne Darlene Darrell Darren Daryl
Dave David Dawn Dean Deanna Debbie Deborah Debra Declan Denise Dennis Derek Desmond Diana Diane Dolly Dominic Donald Donna Doris Dorothy Doug Douglas Drew Duane Duncan Dustin
Dwight Dylan Earl Eddie Edie Eileen Elaine Elena Eli Elias Elijah Elizabeth Ella Ellen Ellie Elliott Ellis Eloise Elsie Emerson Emily Emmett Eric Erica Erin Ethan Eva Evan Eve
Evelyn Everett Faith Faye Finn Fiona Floyd Forrest Frances Frank Frankie Franklin Fred Freddie Gabriel Gabrielle Gail Gareth Garrett Gary Gavin Gene Geoffrey George Georgia
Gerald Gilda Gillian Gina Glen Glenda Glenn Gloria Gordon Grace Graham Grant Greg Gregory Gretchen Gus Gwen Hailey Hannah Harold Harper Harry Harvey Hayley Heather Heidi Helen
Henry Herman Holly Hope Howard Hudson Hunter Ian Ingrid Irene Iris Isaac Isabel Isabella Ivan Ivy Jackie Jackson Jacob Jade Jake James Jamie Jan Jane Janet Janice Jared Jasmine
Jason Jean Jeanette Jeff Jeffrey Jenna Jennifer Jenny Jeremy Jerome Jerry Jesse Jessica Jessie Jill Jillian Jim Jimmy Joan Joann Joanna Joanne Jodie Joe Joel Joey Jonah Jonathan
Jordan Joseph Joshua Joy Joyce Juan Judith Judy Julia Julian Julie June Justin Karl Kate Katelyn Katherine Kathleen Kathryn Kathy Katie Kayla Keith Kelly Kelsey Ken Kendall
Kenneth Kenny Kevin Kim Kimberly Kirk Kristen Kristin Kurt Kyle Kylie Lara Larry Laura Lauren Laurie Lawrence Leah Lee Leigh Leo Leon Leonard Leslie Lewis Liam Lila Lily Linda
Lindsay Lisa Logan Lois Lola Loretta Lori Lorraine Louis Louise Lucas Lucy Luke Lydia Lyle Lynn Mabelle Mackenzie Maddie Madeline Madison Maggie Malcolm Mandy Marc Marcia
Marcus Margaret Margie Margot Maria Marian Marianne Marie Marilyn Mario Marion Marjorie Mark Marlene Marshall Martha Martin Marty Marvin Mary Mason Matt Matthew Maureen Maurice
Max Maxine May Megan Melanie Melinda Melissa Melody Melvin Mercedes Meredith Mia Michael Michelle Miles Millie Miranda Miriam Mitchell Molly Monica Monty Morgan Morris Murray
Naomi Natalie Natasha Nathan Neal Neil Nelson Nettie Nicholas Nick Nicole Nigel Noah Noel Nolan Norma Norman Oliver Olivia Owen Paige Pam Pamela Parker Pat Patrice Patricia
Patrick Patsy Patty Paul Paula Pauline Peggy Penelope Penny Perry Peter Phyllis Polly Preston Priscilla Quentin Quincy Rachel Ralph Ramona Ray Raymond Rebecca Reese Rene Rhonda
Rita Robbie Robert Roberta Robin Robyn Rochelle Rodney Roland Ron Ronald Ronnie Rory Rosa Rosalie Rose Rosemary Rosie Ross Roxanne Roy Ruby Russell Ryan Sabrina Sadie Sally Sam
Samantha Sammy Samuel Sandra Sandy Sara Sarah Scott Sean Seth Shannon Sharon Shaun Shawn Sheila Shelby Sheldon Shelley Sherman Sherry Shirley Sidney Simon Skyler Sofia Sonia
Sophia Sophie Spencer Stacy Stella Stephanie Stephen Steve Steven Stewart Stuart Sue Susan Susie Suzanne Sydney Sylvia Tabitha Tammy Tanya Tara Taylor Ted Teresa Terrence Terry
Tessa Tiffany Tim Timothy Tina Toby Todd Tom Tommy Toni Tony Tracy Travis Trevor Tricia Tristan Troy Tyler Valerie Vanessa Vera Vernon Veronica Vicki Victor Vince Vincent
Vivian Walt Wanda Warren Wayne Wendell Wendy Wesley Whitney Will William Wyatt Yolanda Yvette Yvonne Zoe"""
# Never: words that are rude, body parts, slurs or a giggle when read aloud, as a whole name or as the start of one.
BLOCK = "dick richard willy willie wiener weiner fanny fannie randy rod roger johnson peter john jon jock cox cock hooker beaver bush gay gaylord gaye pussy kitty puss tit titus titty titania boob ass asa bum butt fart poo poop pee pea wee dong wang woody phallus phil lou loo seymour hugh mike ben ophir regina virginia virgil dolores dorcas angus hortense nancy ginger sissy adolph adolf isis karen chad crow enoch oswald moses jesus christian felicia eunice gina jemima mamie mercedes jack jackie ophelia dyke fag knob nob hump screw bang crack damn hell sex nude naked balls nuts lesbos lesley lance gaz fuk fuck shit piss crap slut whore bitch hoe ho homo dildo anal anus rape semen".split()
def bad(n): return n.lower() in BLOCK
WITHIN = "pussy dick cock penis vagina shit fuck cunt bitch slut whore boob nigg fagg titty poop piss anus homo rape porn nude naked hooker".split()
OK_WITHIN = {"grape", "peacock", "drape", "hancock", "homestead", "scraper", "skyscraper", "homer"}
names, seen = [], set()
old48 = re.search(r'OLD_NAME\[48\] = \{(.*?)\};', open('src/gr_store.inc').read(), re.S).group(1)
for n in re.findall(r'"(\w+)"', old48) + (OLD_ENGLISH + ' ' + VICTORIAN + ' ' + STANDARD).split():
    if n in seen or len(n) > 9: continue
    if bad(n): print('left out:', n); continue
    seen.add(n); names.append(n)
rows = [', '.join('"%s"' % n for n in names[i:i + 16]) for i in range(0, len(names), 16)]
open('src/gr_anames.inc', 'w').write('// Animal names: the first ones, then Old English, Victorian and everyday English names. Made by tools/animal_names.py, which leaves out any that do not suit a classroom.\n#define NANAME %d\nstatic const char *const ANAME[NANAME] = {\n    %s};\n' % (len(names), ',\n    '.join(rows)))
print(len(names), 'names')
hits = 0
for f in 'gr_names gr_store gr_game gr_ui gr_sky gr_main gr_sdl gr_dash gr_nav gr_weather gr_birds gr_anames gr_prizes2'.split():
    for ln, line in enumerate(open('src/%s.inc' % f, errors='ignore'), 1):
        for s in re.findall(r'"([^"]*)"', line):
            for w in re.findall(r"[A-Za-z]+", s):
                l = w.lower()
                if l in OK_WITHIN: continue
                if any(b in l for b in WITHIN) or l in ('ass', 'arse', 'butt', 'bum', 'tit', 'tits', 'sex', 'crow', 'damn', 'hell', 'crap', 'fart', 'pee', 'knob', 'hump'): print('CHECK %s.inc:%d %s' % (f, ln, s[:60])); hits += 1
print(hits, 'words to check')
