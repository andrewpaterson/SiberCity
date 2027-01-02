# The utilities trial, and how cities did before it

What `UtilitiesPlan.txt` was written from, on 2027-01-02. None of it is built, and none of it has to be used.

## trial.patch

Lots set aside for power, water, telephones and data when a city is planned, in `SiberCityLib`, with a new class for them in
`UtilityPlaces`. It was begun before the user had said to start, so it was taken out again.

- It was compiled, and made 32 small cities and 6 full-size ones. No test suite was run on it.
- It's older than the plan: nine districts in a full-size city instead of two, and no sewage or civic buildings.
- It doesn't apply to main any more. To see it as it was, from the repository's folder:

      git worktree add ../SiberCityUtilitiesTrial 69ed7f9a
      cd ../SiberCityUtilitiesTrial
      git apply ../SiberCity/UtilitiesTrial/trial.patch

## Measured

Made by `Tools/MeasureCity` without the patch, and from before main was joined on 2027-01-02 with the canal's view and heights
of 16 bits. So they show how things were, and stage 0 of the plan measures again. What each number is, is said at the top of
`MeasureCity.cpp`.

- `days5.txt` to `days9.txt`: two weeks of a small city, as from `MeasureCity --seed 5 --size 192 --people 2000 --days 14`.
- `days11.txt`: two weeks of a full-size one, as from `MeasureCity --seed 11 --days 14`. It took an hour and a half, with others
  running beside it.
- `built-small.txt` and `built-big.txt`: what's built in cities 1 to 32 of each size. Police stations, schools and hospitals
  are counted by storey in the line about rooms. By building they're uses 10, 8 and 9 in the line about lots.

Hunger goes up through each week, and in cities 6, 8 and 11 it's worse in the second. Nobody has looked into why yet.
