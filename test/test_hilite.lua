-- $NHDT-Header: NetHack 5.0 test_hilite.lua 2027/01/02_10:50:00 NetHack-5.0:1.0 $
-- Copyright (c) 2027 by lnuxe.
-- NetHack may be freely redistributed.  See license for details.

-- Regression test for issue #1893: '>-1%' and '<101%' are the documented
-- boundary thresholds for hilite_status but were rejected as invalid.
local configtests = {
 { test = "OPTIONS=hilite_status:hitpoints/<101%/red",
   result = nil
   },
 { test = "OPTIONS=hilite_status:hitpoints/>-1%/red",
   result = nil
   },
 { test = "OPTIONS=hilite_status:hitpoints/>100%/red",
   result = "hilite_status: invalid percentage value '>100%'"
   },
 { test = "OPTIONS=hilite_status:hitpoints/<-1%/red",
   result = "hilite_status threshold '<-1%' is out of range"
   },
};

for _, v in ipairs(configtests) do
   nh.parse_config(v.test);
   local errs = nh.get_config_errors();
   local got = (#errs > 0) and errs[1].error or nil;

   if #errs > 1 or got ~= v.result then
      error("hilite_status: " .. v.test .. " produced " .. #errs
            .. " error(s), first '" .. tostring(got) .. "', expected '"
            .. tostring(v.result) .. "'");
   end
end
